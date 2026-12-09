#pragma once

#include <cstddef>
#include <cstdint>

namespace ecs {

    enum class EnemyType : uint8_t {
        Basic = 0,
        Fast,
        Heavy
    };

    enum class TowerType : uint8_t {
        Basic = 0,
        Slow,
        Bomb
    };

    enum class TargetingPriority : uint8_t {
        First = 0,
        Closest,
        Strongest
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

    struct Tower {
        TowerType type = TowerType::Basic;
        int grid_col = 0;
        int grid_row = 0;
        int level = 1;
        int total_invested = 0;
        int damage = 0;
        float range = 0.0f;        // tiles
        float fire_rate = 0.0f;    // shots/pulses per second
        float cooldown = 0.0f;     // seconds until next shot/pulse
        TargetingPriority targeting = TargetingPriority::First;
        float overclock_timer = 0.0f;
    };

    struct Projectile {
        uint32_t target_entity = 0xFFFFFFFFu;
        float target_x = 0.0f;
        float target_y = 0.0f;
        float speed = 0.0f;        // tiles per second
        int damage = 0;
        float splash_radius = 0.0f;
        TowerType source_type = TowerType::Basic;
    };

}
