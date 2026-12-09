#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>

#include "Config.hpp"
#include "ecs/Components.hpp"
#include "ecs/Registry.hpp"

namespace game {

    constexpr const config::TowerArchetype& tower_archetype(const ecs::TowerType type) noexcept {
        switch (type) {
            case ecs::TowerType::Basic: return config::towers::BASIC;
            case ecs::TowerType::Slow:  return config::towers::SLOW;
            case ecs::TowerType::Bomb:  return config::towers::BOMB;
        }
        return config::towers::BASIC;
    }

    inline bool can_upgrade_tower(const ecs::Tower& tower) noexcept {
        return tower.level < config::towers::MAX_LEVEL;
    }

    inline int tower_upgrade_cost(const ecs::Tower& tower) noexcept {
        if (!can_upgrade_tower(tower)) return 0;
        return tower_archetype(tower.type).upgrade_cost * tower.level;
    }

    inline int tower_sell_refund(const ecs::Tower& tower) noexcept {
        if (tower.total_invested <= 0) return 0;
        return static_cast<int>(static_cast<float>(tower.total_invested) * config::towers::SELL_REFUND_RATIO);
    }

    inline ecs::TargetingPriority next_targeting_priority(const ecs::TargetingPriority current) noexcept {
        switch (current) {
            case ecs::TargetingPriority::First:     return ecs::TargetingPriority::Closest;
            case ecs::TargetingPriority::Closest:   return ecs::TargetingPriority::Strongest;
            case ecs::TargetingPriority::Strongest: return ecs::TargetingPriority::First;
        }
        return ecs::TargetingPriority::First;
    }

    inline ecs::Entity find_tower_at(const ecs::Registry& registry, const int col, const int row) noexcept {
        for (size_t i = 0; i < registry.towers.size(); ++i) {
            const ecs::Tower& tower = registry.towers.component_at(i);
            if (tower.grid_col == col && tower.grid_row == row) {
                return registry.towers.entity_at(i);
            }
        }
        return ecs::INVALID_ENTITY;
    }

    inline ecs::Entity select_tower_target(const ecs::Registry& registry,
                                           const ecs::Position& tower_pos,
                                           const ecs::Tower& tower) noexcept {
        const float range_sq = tower.range * tower.range;
        ecs::Entity best_entity = ecs::INVALID_ENTITY;
        float best_primary = 0.0f;
        float best_tiebreak = 0.0f;

        for (size_t i = 0; i < registry.enemies.size(); ++i) {
            const ecs::Entity enemy_entity = registry.enemies.entity_at(i);
            const ecs::Position* enemy_pos = registry.positions.try_get(enemy_entity);
            const ecs::Health* health = registry.healths.try_get(enemy_entity);
            if (enemy_pos == nullptr || health == nullptr || health->hp <= 0) continue;

            const float dx = enemy_pos->x - tower_pos.x;
            const float dy = enemy_pos->y - tower_pos.y;
            const float dist_sq = dx * dx + dy * dy;
            if (dist_sq > range_sq) continue;

            const ecs::PathFollower* pf = registry.path_followers.try_get(enemy_entity);
            const float progress = (pf != nullptr) ? pf->distance_traveled : 0.0f;

            bool is_better = false;
            if (best_entity == ecs::INVALID_ENTITY) {
                is_better = true;
            } else {
                switch (tower.targeting) {
                    case ecs::TargetingPriority::First:
                        is_better = progress > best_primary;
                        break;
                    case ecs::TargetingPriority::Closest:
                        is_better = dist_sq < best_primary;
                        break;
                    case ecs::TargetingPriority::Strongest: {
                        const float hp_val = static_cast<float>(health->hp);
                        is_better = (hp_val > best_primary) ||
                                    (hp_val == best_primary && progress > best_tiebreak);
                        break;
                    }
                }
            }

            if (is_better) {
                best_entity = enemy_entity;
                switch (tower.targeting) {
                    case ecs::TargetingPriority::First:
                        best_primary = progress;
                        best_tiebreak = progress;
                        break;
                    case ecs::TargetingPriority::Closest:
                        best_primary = dist_sq;
                        best_tiebreak = progress;
                        break;
                    case ecs::TargetingPriority::Strongest:
                        best_primary = static_cast<float>(health->hp);
                        best_tiebreak = progress;
                        break;
                }
            }
        }

        return best_entity;
    }

    inline void tower_attack_system(ecs::Registry& registry, const float dt) {
        if (dt <= 0.0f) return;

        for (size_t i = 0; i < registry.towers.size(); ++i) {
            const ecs::Entity tower_entity = registry.towers.entity_at(i);
            ecs::Tower& tower = registry.towers.component_at(i);
            const ecs::Position* tower_pos = registry.positions.try_get(tower_entity);
            if (tower_pos == nullptr || tower.fire_rate <= 0.0f) continue;

            const float rate_mult = (tower.overclock_timer > 0.0f) ? config::towers::OVERCLOCK_MULTIPLIER : 1.0f;
            if (tower.overclock_timer > 0.0f) {
                tower.overclock_timer = std::max(0.0f, tower.overclock_timer - dt);
            }

            if (tower.cooldown > 0.0f) {
                tower.cooldown -= dt * rate_mult;
            }
            if (tower.cooldown > 0.0f) continue;

            const config::TowerArchetype& stats = tower_archetype(tower.type);

            if (tower.type == ecs::TowerType::Slow) {
                const float range_sq = tower.range * tower.range;
                bool hit_any = false;

                for (size_t e = 0; e < registry.enemies.size(); ++e) {
                    const ecs::Entity enemy_entity = registry.enemies.entity_at(e);
                    const ecs::Position* enemy_pos = registry.positions.try_get(enemy_entity);
                    const ecs::Health* health = registry.healths.try_get(enemy_entity);
                    if (enemy_pos == nullptr || health == nullptr || health->hp <= 0) continue;

                    const float dx = enemy_pos->x - tower_pos->x;
                    const float dy = enemy_pos->y - tower_pos->y;
                    if (dx * dx + dy * dy <= range_sq) {
                        ecs::Enemy& enemy = registry.enemies.component_at(e);
                        enemy.slow_factor = std::min(enemy.slow_factor, stats.slow_factor);
                        enemy.slow_timer = std::max(enemy.slow_timer, stats.slow_duration);
                        hit_any = true;
                    }
                }

                if (hit_any) {
                    tower.cooldown = 1.0f / tower.fire_rate;
                }
            } else {
                const ecs::Entity target = select_tower_target(registry, *tower_pos, tower);
                if (target == ecs::INVALID_ENTITY) continue;

                const ecs::Position* target_pos = registry.positions.try_get(target);
                if (target_pos == nullptr) continue;

                const ecs::Entity proj = registry.create_entity();
                registry.positions.insert(proj, ecs::Position{tower_pos->x, tower_pos->y});
                registry.projectiles.insert(proj, ecs::Projectile{
                    target,
                    target_pos->x,
                    target_pos->y,
                    stats.projectile_speed,
                    tower.damage,
                    stats.splash_radius,
                    tower.type
                });

                tower.cooldown = 1.0f / tower.fire_rate;
            }
        }
    }

    inline void projectile_system(ecs::Registry& registry, const float dt) noexcept {
        if (dt <= 0.0f) return;

        for (size_t i = registry.projectiles.size(); i > 0; --i) {
            const size_t idx = i - 1;
            const ecs::Entity proj_entity = registry.projectiles.entity_at(idx);
            ecs::Projectile& proj = registry.projectiles.component_at(idx);
            ecs::Position* pos = registry.positions.try_get(proj_entity);
            if (pos == nullptr) {
                registry.destroy_entity(proj_entity);
                continue;
            }

            if (proj.target_entity != ecs::INVALID_ENTITY && registry.is_alive(proj.target_entity)) {
                if (const ecs::Position* target_pos = registry.positions.try_get(proj.target_entity);
                    target_pos != nullptr) {
                    proj.target_x = target_pos->x;
                    proj.target_y = target_pos->y;
                }
            }

            const float dx = proj.target_x - pos->x;
            const float dy = proj.target_y - pos->y;
            const float dist = std::sqrt(dx * dx + dy * dy);
            const float step = proj.speed * dt;

            if (dist <= step || dist <= 1e-6f) {
                if (proj.splash_radius > 0.0f) {
                    const float splash_sq = proj.splash_radius * proj.splash_radius;
                    for (size_t e = 0; e < registry.enemies.size(); ++e) {
                        const ecs::Entity enemy_entity = registry.enemies.entity_at(e);
                        const ecs::Position* enemy_pos = registry.positions.try_get(enemy_entity);
                        ecs::Health* health = registry.healths.try_get(enemy_entity);
                        if (enemy_pos == nullptr || health == nullptr || health->hp <= 0) continue;

                        const float ex = enemy_pos->x - proj.target_x;
                        const float ey = enemy_pos->y - proj.target_y;
                        if (ex * ex + ey * ey <= splash_sq) {
                            health->hp -= proj.damage;
                        }
                    }
                } else if (proj.target_entity != ecs::INVALID_ENTITY && registry.is_alive(proj.target_entity)) {
                    if (ecs::Health* health = registry.healths.try_get(proj.target_entity);
                        health != nullptr && health->hp > 0) {
                        health->hp -= proj.damage;
                    }
                }

                registry.destroy_entity(proj_entity);
            } else {
                const float inv_dist = 1.0f / dist;
                pos->x += dx * inv_dist * step;
                pos->y += dy * inv_dist * step;
            }
        }
    }

}
