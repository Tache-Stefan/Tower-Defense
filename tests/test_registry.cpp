#include "ecs/Registry.hpp"

#include <cassert>
#include <iostream>

namespace {

void test_entity_lifecycle_and_recycling() {
    ecs::Registry reg;
    assert(reg.alive_count == 0);
    assert(!reg.is_alive(0));
    assert(!reg.is_alive(ecs::INVALID_ENTITY));

    const ecs::Entity e0 = reg.create_entity();
    const ecs::Entity e1 = reg.create_entity();
    const ecs::Entity e2 = reg.create_entity();

    assert(e0 == 0 && e1 == 1 && e2 == 2);
    assert(reg.alive_count == 3);
    assert(reg.is_alive(e0) && reg.is_alive(e1) && reg.is_alive(e2));

    // Destroying twice or destroying an invalid ID is safe
    reg.destroy_entity(e1);
    reg.destroy_entity(e1);
    reg.destroy_entity(999);
    assert(reg.alive_count == 2);
    assert(!reg.is_alive(e1));

    // Next created entity recycles e1's ID
    const ecs::Entity recycled = reg.create_entity();
    assert(recycled == e1);
    assert(reg.is_alive(recycled));
    assert(reg.alive_count == 3);
}

void test_destroy_cleans_all_components() {
    ecs::Registry reg;
    const ecs::Entity e0 = reg.create_entity();
    const ecs::Entity e1 = reg.create_entity();

    reg.positions.insert(e0, {1.0f, 2.0f});
    reg.healths.insert(e0, {50, 100});
    reg.enemies.insert(e0, {ecs::EnemyType::Fast, 3.2f, 12, 1, 0.0f, 1.0f, 0.0f});
    reg.path_followers.insert(e0, {1, 0.0f, false});

    reg.positions.insert(e1, {3.0f, 4.0f});
    reg.healths.insert(e1, {80, 100});
    reg.enemies.insert(e1, {ecs::EnemyType::Heavy, 1.0f, 35, 3, 0.0f, 1.0f, 0.0f});
    reg.path_followers.insert(e1, {2, 4.5f, false});

    reg.destroy_entity(e0);
    assert(!reg.is_alive(e0));
    assert(!reg.positions.contains(e0));
    assert(!reg.healths.contains(e0));
    assert(!reg.enemies.contains(e0));
    assert(!reg.path_followers.contains(e0));
    assert(reg.positions.size() == 1);
    assert(reg.healths.size() == 1);
    assert(reg.enemies.size() == 1);
    assert(reg.path_followers.size() == 1);

    // Recycled ID starts clean
    const ecs::Entity e_new = reg.create_entity();
    assert(e_new == e0);
    assert(!reg.positions.contains(e_new));
    assert(!reg.healths.contains(e_new));
    assert(!reg.enemies.contains(e_new));
    assert(!reg.path_followers.contains(e_new));

    // Surviving entity is untouched
    assert(reg.positions.get(e1).x == 3.0f);
    assert(reg.healths.get(e1).hp == 80);
    assert(reg.enemies.get(e1).type == ecs::EnemyType::Heavy);
    assert(reg.path_followers.get(e1).waypoint_index == 2);
}

void test_movement_system_iteration() {
    ecs::Registry reg;

    const ecs::Entity enemy1 = reg.create_entity();
    reg.positions.insert(enemy1, {0.0f, 0.0f});
    reg.velocities.insert(enemy1, {2.0f, 1.0f});

    const ecs::Entity static_tower = reg.create_entity();
    reg.positions.insert(static_tower, {100.0f, 100.0f});

    const ecs::Entity enemy2 = reg.create_entity();
    reg.positions.insert(enemy2, {10.0f, 5.0f});
    reg.velocities.insert(enemy2, {-1.0f, 3.0f});

    for (size_t i = 0; i < reg.velocities.size(); ++i) {
        const ecs::Entity entity = reg.velocities.entity_at(i);
        const ecs::Velocity& vel = reg.velocities.component_at(i);
        if (ecs::Position* pos = reg.positions.try_get(entity)) {
            pos->x += vel.vx;
            pos->y += vel.vy;
        }
    }

    assert(reg.positions.get(enemy1).x == 2.0f);
    assert(reg.positions.get(enemy1).y == 1.0f);
    assert(reg.positions.get(static_tower).x == 100.0f);
    assert(reg.positions.get(static_tower).y == 100.0f);
    assert(reg.positions.get(enemy2).x == 9.0f);
    assert(reg.positions.get(enemy2).y == 8.0f);
}

void test_clear() {
    ecs::Registry reg;
    const ecs::Entity e0 = reg.create_entity();
    reg.positions.insert(e0, {5.0f, 6.0f});
    reg.healths.insert(e0, {25, 25});
    reg.enemies.insert(e0, {ecs::EnemyType::Basic, 1.8f, 15, 1, 0.0f, 1.0f, 0.0f});
    reg.path_followers.insert(e0, {1, 0.0f, false});

    reg.clear();
    assert(reg.alive_count == 0);
    assert(!reg.is_alive(e0));
    assert(reg.positions.empty());
    assert(reg.healths.empty());
    assert(reg.enemies.empty());
    assert(reg.path_followers.empty());

    const ecs::Entity fresh = reg.create_entity();
    assert(fresh == 0);
    assert(reg.alive_count == 1);
}

}

int main() {
    test_entity_lifecycle_and_recycling();
    test_destroy_cleans_all_components();
    test_movement_system_iteration();
    test_clear();

    std::cout << "All Registry tests passed!\n";
    return 0;
}
