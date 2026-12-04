#pragma once

namespace ecs {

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

}
