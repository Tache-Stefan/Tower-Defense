#pragma once

#include <cstddef>
#include <cstdint>

namespace ecs {

    enum class EnemyType : uint8_t {
        Basic = 0,
        Fast,
        Heavy
    };

    struct Position {
        float x = 0.0f;
        float y = 0.0f;
    };

    struct Velocity {
        float vx = 0.0f;
        float vy = 0.0f;
    };

    struct Health {
        int hp = 0;
        int max_hp = 0;
    };

    struct Enemy {
        EnemyType type = EnemyType::Basic;
        float base_speed = 0.0f;   // tiles per second
        int gold_reward = 0;
        int base_damage = 1;
        float slow_timer = 0.0f;
        float slow_factor = 1.0f;  // 1.0 = normal speed, < 1.0 = slowed
        float freeze_timer = 0.0f;
    };

    struct PathFollower {
        size_t waypoint_index = 1;
        float distance_traveled = 0.0f;
        bool reached_end = false;
    };

}
