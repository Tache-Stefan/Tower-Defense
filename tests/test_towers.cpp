#include "game/GameSession.hpp"
#include "game/TowerSystems.hpp"

#include <cassert>
#include <cmath>
#include <iostream>

namespace {

bool approx_eq(const float a, const float b, const float eps = 1e-4f) {
    return std::fabs(a - b) <= eps;
}

void test_build_validation() {
    game::GameSession session;
    const int start_gold = session.gold;

    // Cannot build on Path, Blocked, or out-of-bounds
    assert(session.build_tower(0, 2, ecs::TowerType::Basic) == ecs::INVALID_ENTITY);
    assert(session.build_tower(2, 0, ecs::TowerType::Basic) == ecs::INVALID_ENTITY);
    assert(session.build_tower(-1, 0, ecs::TowerType::Basic) == ecs::INVALID_ENTITY);
    assert(session.gold == start_gold);

    // Valid build on Buildable tile (1, 1)
    const ecs::Entity tower = session.build_tower(1, 1, ecs::TowerType::Basic);
    assert(tower != ecs::INVALID_ENTITY);
    assert(session.registry.is_alive(tower));
    assert(session.map.tile_at(1, 1) == game::TileType::Occupied);
    assert(session.tower_at(1, 1) == tower);
    assert(session.gold == start_gold - config::towers::BASIC.cost);

    // Cannot build on already Occupied tile
    assert(session.build_tower(1, 1, ecs::TowerType::Slow) == ecs::INVALID_ENTITY);

    // Cannot build when gold is insufficient
    session.gold = config::towers::BOMB.cost - 1;
    assert(session.build_tower(1, 3, ecs::TowerType::Bomb) == ecs::INVALID_ENTITY);
    assert(session.map.tile_at(1, 3) == game::TileType::Buildable);
}

void test_upgrade_and_sell() {
    game::GameSession session;
    session.add_gold(500);

    const ecs::Entity tower = session.build_tower(1, 1, ecs::TowerType::Basic);
    assert(tower != ecs::INVALID_ENTITY);

    const ecs::Tower& t = session.registry.towers.get(tower);
    assert(t.level == 1);
    assert(t.total_invested == config::towers::BASIC.cost);

    // Upgrade 1 -> 2
    const int cost_lvl1 = game::tower_upgrade_cost(t);
    const int gold_before_u1 = session.gold;
    assert(session.upgrade_tower(tower));
    assert(session.gold == gold_before_u1 - cost_lvl1);
    assert(t.level == 2);
    assert(t.total_invested == config::towers::BASIC.cost + cost_lvl1);
    assert(t.damage == config::towers::BASIC.damage + config::towers::BASIC.damage_per_level);
    assert(approx_eq(t.range, config::towers::BASIC.range + config::towers::BASIC.range_per_level));
    assert(approx_eq(t.fire_rate, config::towers::BASIC.fire_rate + config::towers::BASIC.fire_rate_per_level));

    // Upgrade 2 -> 3 (MAX_LEVEL)
    const int cost_lvl2 = game::tower_upgrade_cost(t);
    assert(session.upgrade_tower(tower));
    assert(t.level == config::towers::MAX_LEVEL);
    assert(t.total_invested == config::towers::BASIC.cost + cost_lvl1 + cost_lvl2);
    assert(!game::can_upgrade_tower(t));
    assert(game::tower_upgrade_cost(t) == 0);

    // Cannot upgrade beyond MAX_LEVEL
    const int gold_at_max = session.gold;
    assert(!session.upgrade_tower(tower));
    assert(session.gold == gold_at_max);

    // Sell -> 70% refund of total_invested, tile resets to Buildable
    const int expected_refund = static_cast<int>(
        static_cast<float>(t.total_invested) * config::towers::SELL_REFUND_RATIO
    );
    assert(game::tower_sell_refund(t) == expected_refund);

    assert(session.sell_tower(tower));
    assert(session.gold == gold_at_max + expected_refund);
    assert(!session.registry.is_alive(tower));
    assert(session.map.tile_at(1, 1) == game::TileType::Buildable);
    assert(session.tower_at(1, 1) == ecs::INVALID_ENTITY);
}

void test_targeting_priorities() {
    game::GameSession session;
    const ecs::Entity tower_entity = session.build_tower(2, 1, ecs::TowerType::Basic);
    assert(tower_entity != ecs::INVALID_ENTITY);

    const ecs::Position tower_pos = session.registry.positions.get(tower_entity);
    ecs::Tower& tower = session.registry.towers.get(tower_entity);

    // Spawn 4 enemies and place them manually
    const ecs::Entity e_first = game::spawn_enemy(session.registry, session.map, ecs::EnemyType::Basic);
    const ecs::Entity e_closest = game::spawn_enemy(session.registry, session.map, ecs::EnemyType::Basic);
    const ecs::Entity e_strongest = game::spawn_enemy(session.registry, session.map, ecs::EnemyType::Heavy);
    const ecs::Entity e_out = game::spawn_enemy(session.registry, session.map, ecs::EnemyType::Heavy);

    // e_first: in range, furthest along path
    session.registry.positions.get(e_first) = ecs::Position{tower_pos.x + 2.0f, tower_pos.y};
    session.registry.path_followers.get(e_first).distance_traveled = 10.0f;
    session.registry.healths.get(e_first).hp = 40;

    // e_closest: nearest to tower
    session.registry.positions.get(e_closest) = ecs::Position{tower_pos.x + 0.5f, tower_pos.y};
    session.registry.path_followers.get(e_closest).distance_traveled = 2.0f;
    session.registry.healths.get(e_closest).hp = 30;

    // e_strongest: highest HP in range
    session.registry.positions.get(e_strongest) = ecs::Position{tower_pos.x + 1.5f, tower_pos.y};
    session.registry.path_followers.get(e_strongest).distance_traveled = 5.0f;
    session.registry.healths.get(e_strongest).hp = 150;

    // e_out: outside range (should never be picked)
    session.registry.positions.get(e_out) = ecs::Position{tower_pos.x + tower.range + 1.0f, tower_pos.y};
    session.registry.path_followers.get(e_out).distance_traveled = 50.0f;
    session.registry.healths.get(e_out).hp = 999;

    assert(tower.targeting == ecs::TargetingPriority::First);
    assert(game::select_tower_target(session.registry, tower_pos, tower) == e_first);

    assert(session.cycle_tower_targeting(tower_entity));
    assert(tower.targeting == ecs::TargetingPriority::Closest);
    assert(game::select_tower_target(session.registry, tower_pos, tower) == e_closest);

    assert(session.cycle_tower_targeting(tower_entity));
    assert(tower.targeting == ecs::TargetingPriority::Strongest);
    assert(game::select_tower_target(session.registry, tower_pos, tower) == e_strongest);

    assert(session.cycle_tower_targeting(tower_entity));
    assert(tower.targeting == ecs::TargetingPriority::First);
}

void test_basic_tower_combat_and_gold() {
    game::GameSession session;
    const ecs::Entity tower = session.build_tower(2, 1, ecs::TowerType::Basic);
    assert(tower != ecs::INVALID_ENTITY);
    const int gold_after_build = session.gold;

    // Spawn a Basic enemy at spawn {0, 2}; it walks right past {2, 1}
    const ecs::Entity enemy = game::spawn_enemy(session.registry, session.map, ecs::EnemyType::Basic);
    // Give it low enough HP that one Basic tower easily kills it in range
    session.registry.healths.get(enemy).hp = config::towers::BASIC.damage * 2;

    for (int i = 0; i < 300 && session.registry.is_alive(enemy); ++i) {
        session.step_simulation(config::FIXED_DT);
    }

    assert(!session.registry.is_alive(enemy));
    assert(session.gold == gold_after_build + config::enemies::BASIC.gold_reward);
    assert(session.base_hp == game::GameSession::STARTING_BASE_HP);
}

void test_bomb_tower_splash_damage() {
    game::GameSession session;
    const ecs::Entity tower = session.build_tower(2, 1, ecs::TowerType::Bomb);
    assert(tower != ecs::INVALID_ENTITY);

    const ecs::Position tower_pos = session.registry.positions.get(tower);

    const ecs::Entity target = game::spawn_enemy(session.registry, session.map, ecs::EnemyType::Heavy);
    const ecs::Entity nearby = game::spawn_enemy(session.registry, session.map, ecs::EnemyType::Heavy);
    const ecs::Entity far_away = game::spawn_enemy(session.registry, session.map, ecs::EnemyType::Heavy);

    // Freeze enemies so they stay at exact test positions
    session.registry.enemies.get(target).freeze_timer = 10.0f;
    session.registry.enemies.get(nearby).freeze_timer = 10.0f;
    session.registry.enemies.get(far_away).freeze_timer = 10.0f;

    session.registry.positions.get(target) = ecs::Position{tower_pos.x, tower_pos.y + 1.0f};
    session.registry.path_followers.get(target).distance_traveled = 5.0f;

    session.registry.positions.get(nearby) = ecs::Position{tower_pos.x + 0.5f, tower_pos.y + 1.0f};
    session.registry.path_followers.get(nearby).distance_traveled = 4.0f;

    session.registry.positions.get(far_away) = ecs::Position{tower_pos.x + 2.0f, tower_pos.y + 1.0f};
    session.registry.path_followers.get(far_away).distance_traveled = 1.0f;

    const int initial_hp = config::enemies::HEAVY.max_hp;

    // Fire bomb
    game::tower_attack_system(session.registry, config::FIXED_DT);
    assert(session.registry.projectiles.size() == 1);

    // Advance until projectile impacts
    for (int i = 0; i < 60 && !session.registry.projectiles.empty(); ++i) {
        game::projectile_system(session.registry, config::FIXED_DT);
    }
    assert(session.registry.projectiles.empty());

    assert(session.registry.healths.get(target).hp == initial_hp - config::towers::BOMB.damage);
    assert(session.registry.healths.get(nearby).hp == initial_hp - config::towers::BOMB.damage);
    assert(session.registry.healths.get(far_away).hp == initial_hp);
}

void test_slow_tower_aura_and_overclock() {
    game::GameSession session;
    const ecs::Entity tower_entity = session.build_tower(2, 1, ecs::TowerType::Slow);
    assert(tower_entity != ecs::INVALID_ENTITY);

    const ecs::Position tower_pos = session.registry.positions.get(tower_entity);
    ecs::Tower& tower = session.registry.towers.get(tower_entity);

    const ecs::Entity in1 = game::spawn_enemy(session.registry, session.map, ecs::EnemyType::Fast);
    const ecs::Entity in2 = game::spawn_enemy(session.registry, session.map, ecs::EnemyType::Basic);
    const ecs::Entity out = game::spawn_enemy(session.registry, session.map, ecs::EnemyType::Fast);

    session.registry.positions.get(in1) = ecs::Position{tower_pos.x + 1.0f, tower_pos.y};
    session.registry.positions.get(in2) = ecs::Position{tower_pos.x, tower_pos.y + 1.5f};
    session.registry.positions.get(out) = ecs::Position{tower_pos.x + tower.range + 1.0f, tower_pos.y};

    game::tower_attack_system(session.registry, config::FIXED_DT);

    assert(approx_eq(session.registry.enemies.get(in1).slow_factor, config::towers::SLOW.slow_factor));
    assert(approx_eq(session.registry.enemies.get(in1).slow_timer, config::towers::SLOW.slow_duration));
    assert(approx_eq(session.registry.enemies.get(in2).slow_factor, config::towers::SLOW.slow_factor));
    assert(approx_eq(session.registry.enemies.get(in2).slow_timer, config::towers::SLOW.slow_duration));
    assert(approx_eq(session.registry.enemies.get(out).slow_factor, 1.0f));
    assert(approx_eq(session.registry.enemies.get(out).slow_timer, 0.0f));

    // Overclock halves cooldown time (ticks at 2x rate)
    tower.cooldown = 1.0f;
    tower.overclock_timer = 5.0f;
    game::tower_attack_system(session.registry, 0.25f);
    assert(approx_eq(tower.cooldown, 0.5f));
    assert(approx_eq(tower.overclock_timer, 4.75f));
}

}

int main() {
    test_build_validation();
    test_upgrade_and_sell();
    test_targeting_priorities();
    test_basic_tower_combat_and_gold();
    test_bomb_tower_splash_damage();
    test_slow_tower_aura_and_overclock();

    std::cout << "All TowerSystems tests passed!\n";
    return 0;
}
