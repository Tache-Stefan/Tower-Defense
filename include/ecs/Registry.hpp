#pragma once

#include <cstddef>
#include <cstdint>

#include "core/SparseSet.hpp"
#include "core/Vector.hpp"
#include "ecs/Components.hpp"

namespace ecs {

    using Entity = uint32_t;
    static constexpr Entity INVALID_ENTITY = 0xFFFFFFFFu;

    struct Registry {
        my_std::SparseSet<Position> positions;
        my_std::SparseSet<Velocity> velocities;
        my_std::SparseSet<Health> healths;
        my_std::SparseSet<Enemy> enemies;
        my_std::SparseSet<PathFollower> path_followers;
        my_std::SparseSet<Tower> towers;
        my_std::SparseSet<Projectile> projectiles;

        my_std::Vector<Entity> free_entities;
        my_std::Vector<uint8_t> alive;
        Entity next_entity = 0;
        size_t alive_count = 0;

        Entity create_entity() {
            Entity entity = INVALID_ENTITY;
            if (!free_entities.empty()) {
                entity = free_entities.back();
                free_entities.pop_back();
                alive[entity] = 1;
            } else {
                entity = next_entity++;
                alive.push_back(1);
            }

            ++alive_count;
            return entity;
        }

        void destroy_entity(const Entity entity) noexcept {
            if (!is_alive(entity)) return;

            positions.remove(entity);
            velocities.remove(entity);
            healths.remove(entity);
            enemies.remove(entity);
            path_followers.remove(entity);
            towers.remove(entity);
            projectiles.remove(entity);

            alive[entity] = 0;
            free_entities.push_back(entity);
            --alive_count;
        }

        bool is_alive(const Entity entity) const noexcept {
            return entity < alive.size() && alive[entity] != 0;
        }

        void clear() noexcept {
            positions.clear();
            velocities.clear();
            healths.clear();
            enemies.clear();
            path_followers.clear();
            towers.clear();
            projectiles.clear();

            free_entities.clear();
            alive.clear();
            next_entity = 0;
            alive_count = 0;
        }
    };

}
