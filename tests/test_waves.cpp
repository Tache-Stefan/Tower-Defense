#include "game/GameSession.hpp"
#include "game/WaveSystem.hpp"

#include <cassert>
#include <iostream>

namespace {

void test_wave_definitions() {
    static_assert(game::WAVE_COUNT == static_cast<size_t>(config::DEFAULT_TOTAL_WAVES));

    int prev_total = 0;
    for (size_t i = 0; i < game::WAVE_COUNT; ++i) {
        const game::WaveDefinition& def = game::DEFAULT_WAVES[i];
        assert(def.group_count > 0 && def.group_count <= game::MAX_GROUPS_PER_WAVE);

        const int total = game::wave_total_enemies(i);
        assert(total > prev_total);
        prev_total = total;
    }
    assert(game::wave_total_enemies(game::WAVE_COUNT) == 0);
}

void test_spawner_multi_group_timing() {
    const game::Map map = game::Map::create_default();
    ecs::Registry reg;
    game::WaveSpawner spawner;

    // Out-of-bounds wave fails
    assert(!spawner.start_wave(game::WAVE_COUNT));
    assert(!spawner.active);

    // Wave 2 (index 1): 6 Basic + 4 Fast = 10 enemies
    assert(spawner.start_wave(1));
    assert(spawner.active);

    // First enemy spawns immediately on first tick (start_delay = 0)
    const size_t first_tick = game::wave_spawn_system(spawner, reg, map, config::FIXED_DT);
    assert(first_tick == 1);
    assert(reg.enemies.size() == 1);

    // Advance until wave finishes spawning
    size_t total_spawned = first_tick;
    for (int i = 0; i < 2000 && spawner.active; ++i) {
        total_spawned += game::wave_spawn_system(spawner, reg, map, config::FIXED_DT);
    }

    assert(!spawner.active);
    assert(static_cast<int>(total_spawned) == game::wave_total_enemies(1));
    assert(static_cast<int>(reg.enemies.size()) == game::wave_total_enemies(1));

    // Verify both Basic and Fast counts match Wave 2 definition
    int basic_count = 0;
    int fast_count = 0;
    for (size_t i = 0; i < reg.enemies.size(); ++i) {
        if (reg.enemies.component_at(i).type == ecs::EnemyType::Basic) ++basic_count;
        if (reg.enemies.component_at(i).type == ecs::EnemyType::Fast) ++fast_count;
    }
    assert(basic_count == 6);
    assert(fast_count == 4);
}

void test_session_wave_progression_and_victory() {
    game::GameSession session;

    assert(session.can_start_wave());
    assert(session.start_next_wave());
    assert(session.current_wave == 1);
    assert(session.wave_active);
    assert(!session.can_start_wave());
    assert(!session.start_next_wave());

    // Kill every spawned enemy across all 5 waves -> reaches Victory
    for (int wave = 1; wave <= session.total_waves; ++wave) {
        if (wave > 1) {
            assert(session.can_start_wave());
            assert(session.start_next_wave());
            assert(session.current_wave == wave);
        }

        for (int ticks = 0; ticks < 4000 && session.wave_active; ++ticks) {
            for (size_t i = 0; i < session.registry.enemies.size(); ++i) {
                const ecs::Entity e = session.registry.enemies.entity_at(i);
                session.registry.healths.get(e).hp = 0;
            }
            session.update(config::FIXED_DT);
        }

        assert(!session.wave_active);
        assert(session.registry.enemies.empty());
    }

    assert(session.is_victory());
    assert(!session.is_game_over());
    assert(session.gold > game::GameSession::STARTING_GOLD);
    assert(session.base_hp == game::GameSession::STARTING_BASE_HP);
}

void test_session_leaks_trigger_game_over() {
    game::GameSession session;

    // Start waves without killing any enemies until base HP reaches 0
    for (int wave = 0; wave < session.total_waves && !session.is_game_over(); ++wave) {
        if (session.can_start_wave()) {
            session.start_next_wave();
        }
        for (int ticks = 0; ticks < 1000 && session.wave_active && !session.is_game_over(); ++ticks) {
            session.update(config::MAX_FRAME_DT);
        }
    }

    assert(session.is_game_over());
    assert(session.base_hp == 0);
    assert(!session.is_victory());
    assert(!session.can_start_wave());
}

}

int main() {
    test_wave_definitions();
    test_spawner_multi_group_timing();
    test_session_wave_progression_and_victory();
    test_session_leaks_trigger_game_over();

    std::cout << "All WaveSystem tests passed!\n";
    return 0;
}
