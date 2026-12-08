#pragma once

#include <cstddef>

#include "Config.hpp"
#include "ecs/Registry.hpp"
#include "game/EnemySystems.hpp"
#include "game/Map.hpp"
#include "game/WaveSystem.hpp"

namespace game {

    struct GameSession {
        static constexpr int STARTING_BASE_HP = config::STARTING_BASE_HP;
        static constexpr int STARTING_GOLD = config::STARTING_GOLD;
        static constexpr int DEFAULT_TOTAL_WAVES = config::DEFAULT_TOTAL_WAVES;

        ecs::Registry registry;
        Map map;
        WaveSpawner wave_spawner;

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
            enemy_status_system(registry, dt);
            enemy_movement_system(registry, map, dt);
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

        void add_gold(const int amount) noexcept {
            if (amount <= 0) return;
            gold += amount;
        }

        bool spend_gold(const int amount) noexcept {
            if (amount < 0 || gold < amount) return false;
            gold -= amount;
            return true;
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
            return !is_game_over() && current_wave >= total_waves && !wave_active && registry.enemies.empty();
        }
    };

}
