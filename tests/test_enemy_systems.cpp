#include "game/EnemySystems.hpp"
#include "game/GameSession.hpp"

#include <cassert>
#include <cmath>
#include <iostream>

namespace {

bool approx_eq(const float a, const float b, const float eps = 1e-4f) {
    return std::fabs(a - b) <= eps;
}

void test_spawn_archetypes() {
    const game::Map map = game::Map::create_default();
    ecs::Registry reg;

    const ecs::Entity basic = game::spawn_enemy(reg, map, ecs::EnemyType::Basic);
    const ecs::Entity fast = game::spawn_enemy(reg, map, ecs::EnemyType::Fast);
    const ecs::Entity heavy = game::spawn_enemy(reg, map, ecs::EnemyType::Heavy);

    assert(reg.is_alive(basic) && reg.is_alive(fast) && reg.is_alive(heavy));
    assert(reg.enemies.size() == 3);

    const game::Vec2 spawn = map.waypoint_grid_pos(0);
    assert(approx_eq(reg.positions.get(basic).x, spawn.x));
    assert(approx_eq(reg.positions.get(basic).y, spawn.y));

    assert(reg.healths.get(basic).hp == config::enemies::BASIC.max_hp);
    assert(reg.healths.get(fast).hp == config::enemies::FAST.max_hp);
    assert(reg.healths.get(heavy).hp == config::enemies::HEAVY.max_hp);

    assert(reg.enemies.get(fast).base_speed > reg.enemies.get(basic).base_speed);
    assert(reg.enemies.get(basic).base_speed > reg.enemies.get(heavy).base_speed);
    assert(reg.enemies.get(heavy).base_damage == config::enemies::HEAVY.base_damage);
    assert(reg.path_followers.get(basic).waypoint_index == 1);
    assert(!reg.path_followers.get(basic).reached_end);

    // Empty map returns INVALID_ENTITY
    const game::Map empty_map;
    assert(game::spawn_enemy(reg, empty_map, ecs::EnemyType::Basic) == ecs::INVALID_ENTITY);
}

void test_movement_and_corner_turn() {
    const game::Map map = game::Map::create_default();
    ecs::Registry reg;

    // Default path starts at {0,2} -> {4,2} (4 tiles right) -> {4,6} (4 tiles down)
    const ecs::Entity e = game::spawn_enemy(reg, map, ecs::EnemyType::Basic);
    reg.enemies.get(e).base_speed = 2.0f; // 2 tiles/sec

    // Move 1 second -> 2 tiles right to (2.5, 2.5)
    game::enemy_movement_system(reg, map, 1.0f);
    assert(approx_eq(reg.positions.get(e).x, 2.5f));
    assert(approx_eq(reg.positions.get(e).y, 2.5f));
    assert(approx_eq(reg.path_followers.get(e).distance_traveled, 2.0f));
    assert(reg.path_followers.get(e).waypoint_index == 1);

    // Move 1.5 seconds -> 3 tiles: 2 tiles to corner (4.5, 2.5), then 1 tile down to (4.5, 3.5)
    game::enemy_movement_system(reg, map, 1.5f);
    assert(approx_eq(reg.positions.get(e).x, 4.5f));
    assert(approx_eq(reg.positions.get(e).y, 3.5f));
    assert(approx_eq(reg.path_followers.get(e).distance_traveled, 5.0f));
    assert(reg.path_followers.get(e).waypoint_index == 2);
    assert(!reg.path_followers.get(e).reached_end);

    // Move far enough to finish the entire path
    game::enemy_movement_system(reg, map, 100.0f);
    const game::Vec2 base = map.waypoint_grid_pos(map.waypoints.size() - 1);
    assert(approx_eq(reg.positions.get(e).x, base.x));
    assert(approx_eq(reg.positions.get(e).y, base.y));
    assert(reg.path_followers.get(e).reached_end);
}

void test_status_effects() {
    const game::Map map = game::Map::create_default();
    ecs::Registry reg;

    const ecs::Entity e = game::spawn_enemy(reg, map, ecs::EnemyType::Basic);
    reg.enemies.get(e).base_speed = 2.0f;

    // Freeze stops movement completely
    reg.enemies.get(e).freeze_timer = 1.0f;
    const float start_x = reg.positions.get(e).x;
    game::enemy_status_system(reg, 0.5f);
    game::enemy_movement_system(reg, map, 0.5f);
    assert(approx_eq(reg.positions.get(e).x, start_x));
    assert(approx_eq(reg.enemies.get(e).freeze_timer, 0.5f));

    // Expire freeze -> movement resumes
    game::enemy_status_system(reg, 0.5f);
    assert(approx_eq(reg.enemies.get(e).freeze_timer, 0.0f));

    // Apply 50% slow for 1.0s
    reg.enemies.get(e).slow_timer = 1.0f;
    reg.enemies.get(e).slow_factor = 0.5f;
    game::enemy_status_system(reg, 0.5f);
    game::enemy_movement_system(reg, map, 0.5f);
    // Speed 2.0 * 0.5 * 0.5s = 0.5 tiles
    assert(approx_eq(reg.positions.get(e).x, start_x + 0.5f));

    // Expire slow -> slow_factor resets to 1.0
    game::enemy_status_system(reg, 0.5f);
    assert(approx_eq(reg.enemies.get(e).slow_timer, 0.0f));
    assert(approx_eq(reg.enemies.get(e).slow_factor, 1.0f));
}

void test_cleanup_killed_and_leaked() {
    const game::Map map = game::Map::create_default();
    ecs::Registry reg;

    const ecs::Entity killed = game::spawn_enemy(reg, map, ecs::EnemyType::Basic);
    const ecs::Entity alive = game::spawn_enemy(reg, map, ecs::EnemyType::Fast);
    const ecs::Entity leaked = game::spawn_enemy(reg, map, ecs::EnemyType::Heavy);
    const ecs::Entity killed_at_end = game::spawn_enemy(reg, map, ecs::EnemyType::Basic);

    reg.healths.get(killed).hp = 0;
    reg.path_followers.get(leaked).reached_end = true;

    // Killed takes precedence over reached_end
    reg.healths.get(killed_at_end).hp = -5;
    reg.path_followers.get(killed_at_end).reached_end = true;

    const game::EnemyCleanupResult result = game::enemy_cleanup_system(reg);
    assert(result.killed == 2);
    assert(result.leaked == 1);
    assert(result.gold_earned == 2 * config::enemies::BASIC.gold_reward);
    assert(result.base_damage == config::enemies::HEAVY.base_damage);

    assert(!reg.is_alive(killed));
    assert(!reg.is_alive(leaked));
    assert(!reg.is_alive(killed_at_end));
    assert(reg.is_alive(alive));
    assert(reg.enemies.size() == 1);
}

void test_session_integration() {
    game::GameSession session;

    const ecs::Entity heavy = game::spawn_enemy(session.registry, session.map, ecs::EnemyType::Heavy);
    const ecs::Entity fast = game::spawn_enemy(session.registry, session.map, ecs::EnemyType::Fast);

    // Kill the fast enemy immediately -> gold awarded on next simulation tick
    session.registry.healths.get(fast).hp = 0;
    session.update(config::FIXED_DT + 0.0001f);
    assert(!session.registry.is_alive(fast));
    assert(session.gold == game::GameSession::STARTING_GOLD + config::enemies::FAST.gold_reward);
    assert(session.registry.is_alive(heavy));

    // Tick until heavy reaches base and leaks
    for (int i = 0; i < 300 && session.registry.is_alive(heavy); ++i) {
        session.update(config::MAX_FRAME_DT);
    }
    assert(!session.registry.is_alive(heavy));
    assert(session.registry.enemies.empty());
    assert(session.base_hp == game::GameSession::STARTING_BASE_HP - config::enemies::HEAVY.base_damage);
}

}

int main() {
    test_spawn_archetypes();
    test_movement_and_corner_turn();
    test_status_effects();
    test_cleanup_killed_and_leaked();
    test_session_integration();

    std::cout << "All EnemySystems tests passed!\n";
    return 0;
}
