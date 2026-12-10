#pragma once

#include <cstddef>

#include "Config.hpp"
#include "core/Vector.hpp"
#include "ecs/Registry.hpp"
#include "game/EnemySystems.hpp"
#include "game/Map.hpp"
#include "game/TowerSystems.hpp"
#include "game/WaveSystem.hpp"

namespace game {

    struct DebugSpawnBatch {
        ecs::EnemyType type = ecs::EnemyType::Basic;
        int remaining = 0;
    };

    struct DebugSpawnQueue {
        static constexpr float DEFAULT_INTERVAL = 0.35f;

        my_std::Vector<DebugSpawnBatch> batches;
        size_t front_index = 0;
        float timer = 0.0f;

        void enqueue(const ecs::EnemyType type, const int count) {
            if (count <= 0) return;
            batches.push_back(DebugSpawnBatch{type, count});
        }

        void clear() noexcept {
            batches.clear();
            front_index = 0;
            timer = 0.0f;
        }

        bool empty() const noexcept {
            return front_index >= batches.size();
        }
    };

    inline size_t debug_spawn_system(DebugSpawnQueue& queue, ecs::Registry& registry,
                                     const Map& map, const float dt) {
        if (queue.empty() || dt < 0.0f) return 0;

        queue.timer -= dt;
        size_t spawned = 0;

        while (!queue.empty() && queue.timer <= 0.0f) {
            DebugSpawnBatch& batch = queue.batches[queue.front_index];
            if (batch.remaining <= 0) {
                ++queue.front_index;
                continue;
            }

            if (spawn_enemy(registry, map, batch.type) != ecs::INVALID_ENTITY) {
                ++spawned;
            }
            --batch.remaining;
            if (batch.remaining <= 0) {
                ++queue.front_index;
            }

            queue.timer += DebugSpawnQueue::DEFAULT_INTERVAL;
        }

        if (queue.empty()) {
            queue.clear();
        }

        return spawned;
    }

    struct GameSession {
        static constexpr int STARTING_BASE_HP = config::STARTING_BASE_HP;
        static constexpr int STARTING_GOLD = config::STARTING_GOLD;
        static constexpr int DEFAULT_TOTAL_WAVES = config::DEFAULT_TOTAL_WAVES;

        ecs::Registry registry;
        Map map;
        WaveSpawner wave_spawner;
        DebugSpawnQueue debug_spawn_queue;

        int base_hp = STARTING_BASE_HP;
        int gold = STARTING_GOLD;
        int current_wave = 0;
        int total_waves = DEFAULT_TOTAL_WAVES;
        bool wave_active = false;
        bool fast_forward = false;
        float sim_accumulator = 0.0f;

        GameSession() {
            reset();
        }

        void reset() {
            registry.clear();
            map = Map::create_default();
            wave_spawner.reset();
            debug_spawn_queue.clear();
            base_hp = STARTING_BASE_HP;
            gold = STARTING_GOLD;
            current_wave = 0;
            total_waves = DEFAULT_TOTAL_WAVES;
            wave_active = false;
            fast_forward = false;
            sim_accumulator = 0.0f;
        }

        bool can_start_wave() const noexcept {
            return !is_game_over() && !wave_active && current_wave < total_waves;
        }

        bool start_next_wave() noexcept {
            if (!can_start_wave()) return false;
            if (!wave_spawner.start_wave(static_cast<size_t>(current_wave))) return false;
            ++current_wave;
            wave_active = true;
            return true;
        }

        size_t update(float frame_dt) {
            if (frame_dt <= 0.0f || is_game_over() || is_victory()) return 0;

            if (frame_dt > config::MAX_FRAME_DT) {
                frame_dt = config::MAX_FRAME_DT;
            }

            sim_accumulator += frame_dt * speed_multiplier();

            size_t steps = 0;
            while (sim_accumulator >= config::FIXED_DT) {
                step_simulation(config::FIXED_DT);
                sim_accumulator -= config::FIXED_DT;
                ++steps;

                if (is_game_over() || is_victory()) {
                    sim_accumulator = 0.0f;
                    break;
                }
            }

            return steps;
        }

        void step_simulation(const float dt) {
            wave_spawn_system(wave_spawner, registry, map, dt);
            debug_spawn_system(debug_spawn_queue, registry, map, dt);
            enemy_status_system(registry, dt);
            enemy_movement_system(registry, map, dt);
            tower_attack_system(registry, dt);
            projectile_system(registry, dt);
            const EnemyCleanupResult cleanup = enemy_cleanup_system(registry);
            add_gold(cleanup.gold_earned);
            damage_base(cleanup.base_damage);

            if (wave_active && !wave_spawner.active && registry.enemies.empty()) {
                wave_active = false;
            }
        }

        void damage_base(const int amount) noexcept {
            if (amount <= 0) return;
            base_hp -= amount;
            if (base_hp < 0) {
                base_hp = 0;
            }
        }

        void add_base_hp(const int amount) noexcept {
            if (amount <= 0) return;
            base_hp += amount;
        }

        void add_gold(const int amount) noexcept {
            if (amount <= 0) return;
            gold += amount;
        }

        bool spend_gold(const int amount) noexcept {
            if (amount < 0 || gold < amount) return false;
            gold -= amount;
            return true;
        }

        ecs::Entity tower_at(const int col, const int row) const noexcept {
            return find_tower_at(registry, col, row);
        }

        ecs::Entity build_tower(const int col, const int row, const ecs::TowerType type) {
            if (is_game_over() || is_victory()) return ecs::INVALID_ENTITY;
            if (!map.can_build(col, row)) return ecs::INVALID_ENTITY;

            const config::TowerArchetype& stats = tower_archetype(type);
            if (!spend_gold(stats.cost)) return ecs::INVALID_ENTITY;

            map.set_tile(col, row, TileType::Occupied);
            const Vec2 pos = map.tile_center_grid(col, row);
            const ecs::Entity entity = registry.create_entity();
            registry.positions.insert(entity, ecs::Position{pos.x, pos.y});
            registry.towers.insert(entity, ecs::Tower{
                type,
                col,
                row,
                1,
                stats.cost,
                stats.damage,
                stats.range,
                stats.fire_rate,
                0.0f,
                ecs::TargetingPriority::First,
                0.0f
            });
            return entity;
        }

        bool upgrade_tower(const ecs::Entity entity) noexcept {
            if (is_game_over() || is_victory()) return false;
            ecs::Tower* tower = registry.towers.try_get(entity);
            if (tower == nullptr || !can_upgrade_tower(*tower)) return false;

            const int cost = tower_upgrade_cost(*tower);
            if (!spend_gold(cost)) return false;

            const config::TowerArchetype& stats = tower_archetype(tower->type);
            ++tower->level;
            tower->total_invested += cost;
            tower->damage += stats.damage_per_level;
            tower->range += stats.range_per_level;
            tower->fire_rate += stats.fire_rate_per_level;
            return true;
        }

        bool sell_tower(const ecs::Entity entity) noexcept {
            const ecs::Tower* tower = registry.towers.try_get(entity);
            if (tower == nullptr) return false;

            const int col = tower->grid_col;
            const int row = tower->grid_row;
            const int refund = tower_sell_refund(*tower);

            add_gold(refund);
            map.set_tile(col, row, TileType::Buildable);
            registry.destroy_entity(entity);
            return true;
        }

        bool cycle_tower_targeting(const ecs::Entity entity) noexcept {
            ecs::Tower* tower = registry.towers.try_get(entity);
            if (tower == nullptr) return false;
            tower->targeting = next_targeting_priority(tower->targeting);
            return true;
        }

        void spawn_debug_enemies(const ecs::EnemyType type, const int count) {
            if (is_game_over() || is_victory() || count <= 0) return;
            debug_spawn_queue.enqueue(type, count);
        }

        bool trigger_next_wave() noexcept {
            if (is_game_over() || current_wave >= total_waves) return false;
            if (!wave_spawner.start_wave(static_cast<size_t>(current_wave))) return false;
            ++current_wave;
            wave_active = true;
            return true;
        }

        void clear_all_enemies() noexcept {
            debug_spawn_queue.clear();
            for (size_t i = registry.enemies.size(); i > 0; --i) {
                registry.destroy_entity(registry.enemies.entity_at(i - 1));
            }
            if (wave_active && !wave_spawner.active) {
                wave_active = false;
            }
        }

        void toggle_fast_forward() noexcept {
            fast_forward = !fast_forward;
        }

        bool is_fast_forward() const noexcept {
            return fast_forward;
        }

        float speed_multiplier() const noexcept {
            return fast_forward ? config::FAST_FORWARD_SPEED : config::NORMAL_SPEED;
        }

        bool is_game_over() const noexcept {
            return base_hp <= 0;
        }

        bool is_victory() const noexcept {
            return !is_game_over() && current_wave >= total_waves && !wave_active &&
                   registry.enemies.empty() && debug_spawn_queue.empty();
        }
    };

}
