#include "GameSession.hpp"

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

    // Alive entity prevents victory
    const ecs::Entity e = session.registry.create_entity();
    assert(!session.is_victory());
    session.registry.destroy_entity(e);
    assert(session.is_victory());

    // Base HP 0 means Game Over, not Victory
    session.damage_base(session.base_hp);
    assert(session.is_game_over());
    assert(!session.is_victory());
}

}

int main() {
    test_initial_state();
    test_economy_and_base_damage();
    test_fast_forward_and_reset();
    test_victory_condition();

    std::cout << "All GameSession tests passed!\n";
    return 0;
}
