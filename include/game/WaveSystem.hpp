#pragma once

#include <cstddef>

#include "Config.hpp"
#include "ecs/Components.hpp"
#include "ecs/Registry.hpp"
#include "game/EnemySystems.hpp"
#include "game/Map.hpp"

namespace game {

    struct WaveGroup {
        ecs::EnemyType type = ecs::EnemyType::Basic;
        int count = 0;
        float interval = 1.0f;     // seconds between enemies in this group
        float start_delay = 0.0f;  // seconds before first enemy in this group
    };

    inline constexpr size_t MAX_GROUPS_PER_WAVE = 4;
    inline constexpr size_t WAVE_COUNT = static_cast<size_t>(config::DEFAULT_TOTAL_WAVES);

    struct WaveDefinition {
        size_t group_count = 0;
        WaveGroup groups[MAX_GROUPS_PER_WAVE] = {};
    };

    inline constexpr WaveDefinition DEFAULT_WAVES[WAVE_COUNT] = {
        {
            1,
            {
                {ecs::EnemyType::Basic, 5, 1.0f, 0.0f}
            }
        },
        {
            2,
            {
                {ecs::EnemyType::Basic, 6, 0.9f, 0.0f},
                {ecs::EnemyType::Fast,  4, 0.6f, 1.5f}
            }
        },
        {
            3,
            {
                {ecs::EnemyType::Basic, 6, 0.8f,  0.0f},
                {ecs::EnemyType::Heavy, 2, 1.8f,  1.2f},
                {ecs::EnemyType::Fast,  4, 0.55f, 1.0f}
            }
        },
        {
            3,
            {
                {ecs::EnemyType::Fast,  6, 0.5f,  0.0f},
                {ecs::EnemyType::Heavy, 4, 1.5f,  1.0f},
                {ecs::EnemyType::Basic, 8, 0.65f, 1.0f}
            }
        },
        {
            4,
            {
                {ecs::EnemyType::Basic, 8, 0.6f,  0.0f},
                {ecs::EnemyType::Fast,  8, 0.45f, 0.8f},
                {ecs::EnemyType::Heavy, 5, 1.3f,  1.0f},
                {ecs::EnemyType::Fast,  6, 0.4f,  0.8f}
            }
        }
    };

    struct WaveSpawner {
        bool active = false;
        size_t wave_index = 0;
        size_t group_index = 0;
        int spawned_in_group = 0;
        float timer = 0.0f;

        void reset() noexcept {
            active = false;
            wave_index = 0;
            group_index = 0;
            spawned_in_group = 0;
            timer = 0.0f;
        }

        bool start_wave(const size_t zero_based_wave_index) noexcept {
            if (zero_based_wave_index >= WAVE_COUNT) return false;
            const WaveDefinition& def = DEFAULT_WAVES[zero_based_wave_index];
            if (def.group_count == 0) return false;

            active = true;
            wave_index = zero_based_wave_index;
            group_index = 0;
            spawned_in_group = 0;
            timer = def.groups[0].start_delay;
            return true;
        }
    };

    inline constexpr int wave_total_enemies(const size_t zero_based_wave_index) noexcept {
        if (zero_based_wave_index >= WAVE_COUNT) return 0;
        const WaveDefinition& def = DEFAULT_WAVES[zero_based_wave_index];
        int total = 0;
        for (size_t i = 0; i < def.group_count; ++i) {
            if (def.groups[i].count > 0) {
                total += def.groups[i].count;
            }
        }
        return total;
    }

    inline size_t wave_spawn_system(WaveSpawner& spawner, ecs::Registry& registry,
                                    const Map& map, const float dt) {
        if (!spawner.active || dt < 0.0f) return 0;
        if (spawner.wave_index >= WAVE_COUNT) {
            spawner.active = false;
            return 0;
        }

        const WaveDefinition& def = DEFAULT_WAVES[spawner.wave_index];
        spawner.timer -= dt;

        size_t spawned = 0;
        while (spawner.active && spawner.timer <= 0.0f) {
            if (spawner.group_index >= def.group_count) {
                spawner.active = false;
                break;
            }

            const WaveGroup& group = def.groups[spawner.group_index];
            if (group.count <= 0) {
                ++spawner.group_index;
                spawner.spawned_in_group = 0;
                if (spawner.group_index >= def.group_count) {
                    spawner.active = false;
                } else {
                    spawner.timer += def.groups[spawner.group_index].start_delay;
                }
                continue;
            }

            if (spawn_enemy(registry, map, group.type) != ecs::INVALID_ENTITY) {
                ++spawned;
            }
            ++spawner.spawned_in_group;

            if (spawner.spawned_in_group >= group.count) {
                ++spawner.group_index;
                spawner.spawned_in_group = 0;
                if (spawner.group_index >= def.group_count) {
                    spawner.active = false;
                } else {
                    spawner.timer += def.groups[spawner.group_index].start_delay;
                }
            } else {
                spawner.timer += group.interval;
            }
        }

        return spawned;
    }

}
