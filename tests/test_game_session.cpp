#include "game/GameSession.hpp"

#include <cassert>
#include <iostream>

namespace {

void test_initial_state() {
    const game::GameSession session;

    assert(session.base_hp == game::GameSession::STARTING_BASE_HP);
    assert(session.gold == game::GameSession::STARTING_GOLD);
    assert(session.current_wave == 0);
    assert(session.total_waves == game::GameSession::DEFAULT_TOTAL_WAVES);
    assert(!session.wave_active);
    assert(session.speed_multiplier() == config::NORMAL_SPEED);
    assert(!session.is_fast_forward());
    assert(!session.is_game_over());
    assert(!session.is_victory());
    assert(session.registry.alive_count == 0);
    assert(session.map.cols == game::Map::DEFAULT_COLS);
}

void test_economy_and_base_damage() {
    game::GameSession session;

    assert(!session.spend_gold(-10));
    assert(!session.spend_gold(game::GameSession::STARTING_GOLD + 1));
    assert(session.gold == game::GameSession::STARTING_GOLD);

    assert(session.spend_gold(50));
    assert(session.gold == game::GameSession::STARTING_GOLD - 50);

    session.add_gold(-25);
    assert(session.gold == game::GameSession::STARTING_GOLD - 50);
    session.add_gold(30);
    assert(session.gold == game::GameSession::STARTING_GOLD - 20);

    session.damage_base(-5);
    assert(session.base_hp == game::GameSession::STARTING_BASE_HP);

    session.damage_base(5);
    assert(session.base_hp == game::GameSession::STARTING_BASE_HP - 5);
    assert(!session.is_game_over());

    session.damage_base(999);
    assert(session.base_hp == 0);
    assert(session.is_game_over());
}

void test_fast_forward_and_reset() {
    game::GameSession session;

    session.toggle_fast_forward();
    assert(session.is_fast_forward());
    assert(session.speed_multiplier() == config::FAST_FORWARD_SPEED);

    session.toggle_fast_forward();
    assert(!session.is_fast_forward());
    assert(session.speed_multiplier() == config::NORMAL_SPEED);

    // Mutate session state and verify reset restores defaults
    session.toggle_fast_forward();
    session.spend_gold(100);
    session.damage_base(10);
    session.current_wave = 3;
    session.wave_active = true;
    session.map.set_tile(0, 0, game::TileType::Occupied);
    const ecs::Entity e = session.registry.create_entity();
    session.registry.positions.insert(e, {10.0f, 20.0f});

    session.reset();
    assert(session.base_hp == game::GameSession::STARTING_BASE_HP);
    assert(session.gold == game::GameSession::STARTING_GOLD);
    assert(session.current_wave == 0);
    assert(!session.wave_active);
    assert(session.speed_multiplier() == config::NORMAL_SPEED);
    assert(session.registry.alive_count == 0);
    assert(session.map.tile_at(0, 0) == game::TileType::Buildable);
}

void test_victory_condition() {
    game::GameSession session;
    session.current_wave = session.total_waves;
    session.wave_active = false;
    assert(session.is_victory());

    // Non-enemy entity (e.g., a placed tower) does NOT prevent victory
    const ecs::Entity tower = session.registry.create_entity();
    session.registry.positions.insert(tower, {2.5f, 3.5f});
    assert(session.is_victory());

    // Alive enemy entity prevents victory until destroyed
    const ecs::Entity enemy = session.registry.create_entity();
    session.registry.enemies.insert(enemy, {ecs::EnemyType::Basic, 1.8f, 15, 1, 0.0f, 1.0f, 0.0f});
    assert(!session.is_victory());
    session.registry.destroy_entity(enemy);
    assert(session.is_victory());

    // Base HP 0 means Game Over, not Victory
    session.damage_base(session.base_hp);
    assert(session.is_game_over());
    assert(!session.is_victory());
}

void test_fixed_timestep_update() {
    game::GameSession session;
    assert(session.can_start_wave());

    // Zero or negative dt runs 0 steps
    assert(session.update(0.0f) == 0);
    assert(session.update(-0.5f) == 0);

    // 1x speed: 6 fixed steps
    const float sample_dt = config::FIXED_DT * 6.0f + 0.0001f;
    const size_t steps_1x = session.update(sample_dt);
    assert(steps_1x == 6);

    // 2x speed runs twice as many steps for the same frame_dt
    session.reset();
    session.toggle_fast_forward();
    const size_t steps_2x = session.update(sample_dt);
    assert(steps_2x == 12);

    // Large frame spike is clamped to MAX_FRAME_DT
    session.reset();
    session.toggle_fast_forward();
    const size_t max_dt_steps = session.update(config::MAX_FRAME_DT);
    session.reset();
    session.toggle_fast_forward();
    const size_t clamped_steps = session.update(5.0f);
    assert(max_dt_steps > 0);
    assert(clamped_steps == max_dt_steps);

    // Reset clears leftover accumulator
    session.reset();
    assert(session.sim_accumulator == 0.0f);

    // Stops ticking on Game Over
    session.damage_base(session.base_hp);
    assert(!session.can_start_wave());
    assert(session.update(0.1f) == 0);
}

void test_debug_session_helpers() {
    game::GameSession session;

    // add_base_hp ignores non-positive values and adds positive values
    const int initial_hp = session.base_hp;
    session.add_base_hp(0);
    session.add_base_hp(-5);
    assert(session.base_hp == initial_hp);
    session.add_base_hp(10);
    assert(session.base_hp == initial_hp + 10);

    // spawn_debug_enemies enqueues staggered spawns and respects reset/clear
    session.spawn_debug_enemies(ecs::EnemyType::Fast, 0);
    assert(session.debug_spawn_queue.empty());

    session.spawn_debug_enemies(ecs::EnemyType::Heavy, 3);
    assert(!session.debug_spawn_queue.empty());

    // First fixed step spawns the 1st enemy immediately
    session.update(config::FIXED_DT);
    assert(session.registry.enemies.size() == 1);
    assert(session.registry.enemies.component_at(0).type == ecs::EnemyType::Heavy);

    // Advancing across two intervals in frame-sized steps spawns the remaining 2 enemies
    for (int i = 0; i < 8; ++i) {
        session.update(0.1f);
    }
    assert(session.registry.enemies.size() == 3);
    assert(session.debug_spawn_queue.empty());

    // clear_all_enemies clears both active enemies and pending DebugSpawnQueue without awarding gold
    session.spawn_debug_enemies(ecs::EnemyType::Basic, 4);
    session.update(config::FIXED_DT);
    assert(session.registry.enemies.size() == 4);
    assert(!session.debug_spawn_queue.empty());

    const int gold_before_clear = session.gold;
    const int hp_before_clear = session.base_hp;
    session.clear_all_enemies();
    assert(session.registry.enemies.empty());
    assert(session.debug_spawn_queue.empty());
    assert(session.gold == gold_before_clear);
    assert(session.base_hp == hp_before_clear);

    // trigger_next_wave advances even while a wave is already active
    assert(session.start_next_wave());
    assert(session.current_wave == 1);
    assert(session.wave_active);
    assert(session.trigger_next_wave());
    assert(session.current_wave == 2);
    assert(session.wave_active);

    // clear_all_enemies clears wave_active when wave_spawner has finished spawning
    session.wave_spawner.active = false;
    session.spawn_debug_enemies(ecs::EnemyType::Basic, 1);
    session.update(config::FIXED_DT);
    assert(session.registry.enemies.size() == 1);
    session.clear_all_enemies();
    assert(!session.wave_active);
}

}

int main() {
    test_initial_state();
    test_economy_and_base_damage();
    test_fast_forward_and_reset();
    test_victory_condition();
    test_fixed_timestep_update();
    test_debug_session_helpers();

    std::cout << "All GameSession tests passed!\n";
    return 0;
}
