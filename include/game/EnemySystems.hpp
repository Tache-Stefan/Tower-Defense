#pragma once

#include <cmath>
#include <cstddef>

#include "Config.hpp"
#include "ecs/Components.hpp"
#include "ecs/Registry.hpp"
#include "game/Map.hpp"

namespace game {

    struct EnemyCleanupResult {
        int gold_earned = 0;
        int base_damage = 0;
        size_t killed = 0;
        size_t leaked = 0;
    };

    constexpr const config::EnemyArchetype& enemy_archetype(const ecs::EnemyType type) noexcept {
        switch (type) {
            case ecs::EnemyType::Basic: return config::enemies::BASIC;
            case ecs::EnemyType::Fast:  return config::enemies::FAST;
            case ecs::EnemyType::Heavy: return config::enemies::HEAVY;
        }
        return config::enemies::BASIC;
    }

    inline ecs::Entity spawn_enemy(ecs::Registry& registry, const Map& map, const ecs::EnemyType type) {
        if (map.waypoints.empty()) return ecs::INVALID_ENTITY;

        const config::EnemyArchetype& stats = enemy_archetype(type);
        const Vec2 spawn_pos = map.waypoint_grid_pos(0);

        const ecs::Entity entity = registry.create_entity();
        registry.positions.insert(entity, ecs::Position{spawn_pos.x, spawn_pos.y});
        registry.healths.insert(entity, ecs::Health{stats.max_hp, stats.max_hp});
        registry.enemies.insert(entity, ecs::Enemy{
            type,
            stats.speed,
            stats.gold_reward,
            stats.base_damage,
            0.0f,
            1.0f,
            0.0f
        });
        registry.path_followers.insert(entity, ecs::PathFollower{
            1,
            0.0f,
            map.waypoints.size() <= 1
        });

        return entity;
    }

    inline void enemy_status_system(ecs::Registry& registry, const float dt) noexcept {
        if (dt <= 0.0f) return;

        for (size_t i = 0; i < registry.enemies.size(); ++i) {
            ecs::Enemy& enemy = registry.enemies.component_at(i);

            if (enemy.freeze_timer > 0.0f) {
                enemy.freeze_timer -= dt;
                if (enemy.freeze_timer < 0.0f) {
                    enemy.freeze_timer = 0.0f;
                }
            }

            if (enemy.slow_timer > 0.0f) {
                enemy.slow_timer -= dt;
                if (enemy.slow_timer <= 0.0f) {
                    enemy.slow_timer = 0.0f;
                    enemy.slow_factor = 1.0f;
                }
            }
        }
    }

    inline void enemy_movement_system(ecs::Registry& registry, const Map& map, const float dt) noexcept {
        if (dt <= 0.0f || map.waypoints.size() < 2) return;

        for (size_t i = 0; i < registry.path_followers.size(); ++i) {
            const ecs::Entity entity = registry.path_followers.entity_at(i);
            ecs::PathFollower& pf = registry.path_followers.component_at(i);
            if (pf.reached_end) continue;

            const ecs::Enemy* enemy = registry.enemies.try_get(entity);
            ecs::Position* pos = registry.positions.try_get(entity);
            if (enemy == nullptr || pos == nullptr) continue;

            if (enemy->freeze_timer > 0.0f) continue;

            const float speed_scale = (enemy->slow_timer > 0.0f) ? enemy->slow_factor : 1.0f;
            const float effective_speed = enemy->base_speed * speed_scale;
            if (effective_speed <= 0.0f) continue;

            float remaining = effective_speed * dt;
            while (remaining > 0.0f && pf.waypoint_index < map.waypoints.size()) {
                const Vec2 target = map.waypoint_grid_pos(pf.waypoint_index);
                const float dx = target.x - pos->x;
                const float dy = target.y - pos->y;
                const float dist = std::sqrt(dx * dx + dy * dy);

                if (dist <= remaining || dist <= 1e-6f) {
                    pos->x = target.x;
                    pos->y = target.y;
                    pf.distance_traveled += dist;
                    remaining -= dist;
                    ++pf.waypoint_index;

                    if (pf.waypoint_index >= map.waypoints.size()) {
                        pf.reached_end = true;
                        break;
                    }
                } else {
                    const float inv_dist = 1.0f / dist;
                    pos->x += dx * inv_dist * remaining;
                    pos->y += dy * inv_dist * remaining;
                    pf.distance_traveled += remaining;
                    remaining = 0.0f;
                }
            }
        }
    }

    inline EnemyCleanupResult enemy_cleanup_system(ecs::Registry& registry) noexcept {
        EnemyCleanupResult result;

        for (size_t i = registry.enemies.size(); i > 0; --i) {
            const size_t idx = i - 1;
            const ecs::Entity entity = registry.enemies.entity_at(idx);
            const ecs::Enemy& enemy = registry.enemies.component_at(idx);

            const ecs::Health* health = registry.healths.try_get(entity);
            const ecs::PathFollower* pf = registry.path_followers.try_get(entity);

            if (health != nullptr && health->hp <= 0) {
                result.gold_earned += enemy.gold_reward;
                ++result.killed;
                registry.destroy_entity(entity);
            } else if (pf != nullptr && pf->reached_end) {
                result.base_damage += enemy.base_damage;
                ++result.leaked;
                registry.destroy_entity(entity);
            }
        }

        return result;
    }

}
