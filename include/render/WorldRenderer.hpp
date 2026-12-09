#pragma once

#include "game/GameSession.hpp"
#include "game/Map.hpp"

namespace render {

    struct WorldRenderer {
        void clear_background() const;
        void draw_world(const game::GameSession& session,
                        const game::GridCoord* hovered_tile = nullptr,
                        const game::GridCoord* selected_tile = nullptr) const;
        void draw_map(const game::Map& map,
                      const game::GridCoord* hovered_tile = nullptr) const;
        void draw_towers(const game::GameSession& session,
                         const game::GridCoord* selected_tile = nullptr) const;
        void draw_enemies(const game::GameSession& session) const;
        void draw_projectiles(const game::GameSession& session) const;
    };

}
