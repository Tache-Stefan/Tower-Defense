#include "Map.hpp"

#include <cassert>
#include <iostream>

namespace {

void test_default_map_layout() {
    const game::Map map = game::Map::create_default();

    assert(map.cols == game::Map::DEFAULT_COLS);
    assert(map.rows == game::Map::DEFAULT_ROWS);
    assert(map.tiles.size() == static_cast<size_t>(map.cols * map.rows));
    assert(map.waypoints.size() >= 2);

    // Every waypoint must be in bounds and marked as Path
    for (size_t i = 0; i < map.waypoints.size(); ++i) {
        const game::GridCoord wp = map.waypoints[i];
        assert(map.in_bounds(wp.col, wp.row));
        assert(map.tile_at(wp.col, wp.row) == game::TileType::Path);
        assert(!map.can_build(wp.col, wp.row));
    }

    // Mid-segment path tile is carved
    assert(map.tile_at(2, 2) == game::TileType::Path);
    assert(map.tile_at(4, 4) == game::TileType::Path);

    // Blocked and buildable tiles exist
    assert(map.tile_at(2, 0) == game::TileType::Blocked);
    assert(!map.can_build(2, 0));
    assert(map.tile_at(0, 0) == game::TileType::Buildable);
    assert(map.can_build(0, 0));

    // Out of bounds defaults to Blocked
    assert(!map.in_bounds(-1, 0));
    assert(!map.in_bounds(map.cols, 0));
    assert(map.tile_at(-1, 0) == game::TileType::Blocked);
    assert(!map.can_build(map.cols, map.rows));
}

void test_tile_mutation() {
    game::Map map = game::Map::create_default();

    assert(map.can_build(1, 1));
    assert(map.set_tile(1, 1, game::TileType::Occupied));
    assert(map.tile_at(1, 1) == game::TileType::Occupied);
    assert(!map.can_build(1, 1));

    assert(map.set_tile(1, 1, game::TileType::Buildable));
    assert(map.can_build(1, 1));

    assert(!map.set_tile(-1, 5, game::TileType::Occupied));
}

void test_coordinate_conversion() {
    game::Map map = game::Map::create_default();
    map.origin_x = 128.0f;
    map.origin_y = 64.0f;
    map.tile_size = 64.0f;

    const game::Vec2 center = map.tile_center(3, 5);
    assert(center.x == 128.0f + 3.5f * 64.0f);
    assert(center.y == 64.0f + 5.5f * 64.0f);

    game::GridCoord coord;
    assert(map.screen_to_grid(center.x, center.y, coord));
    assert(coord == (game::GridCoord{3, 5}));

    // Left / above map origin should fail
    assert(!map.screen_to_grid(127.9f, 64.0f, coord));
    assert(!map.screen_to_grid(128.0f, 63.9f, coord));

    // Past right / bottom edge should fail
    const float max_x = map.origin_x + static_cast<float>(map.cols) * map.tile_size;
    const float max_y = map.origin_y + static_cast<float>(map.rows) * map.tile_size;
    assert(!map.screen_to_grid(max_x, map.origin_y, coord));
    assert(!map.screen_to_grid(map.origin_x, max_y, coord));
}

void test_fit_to_viewport() {
    game::Map map = game::Map::create_default();
    const auto vw = static_cast<float>(config::WINDOW_WIDTH);
    const auto vh = static_cast<float>(config::WINDOW_HEIGHT);
    map.fit_to_viewport(vw, vh, config::TOP_BAR_HEIGHT, config::MAP_VIEWPORT_PADDING);

    // 16x9 in (1248 x 632) -> floor(min(78, 70.22)) = 70
    assert(map.tile_size == 70.0f);
    assert(map.origin_x == 80.0f);
    assert(map.origin_y == 73.0f);

    // Fits entirely within the viewport
    const float right = map.origin_x + static_cast<float>(map.cols) * map.tile_size;
    const float bottom = map.origin_y + static_cast<float>(map.rows) * map.tile_size;
    assert(right <= vw);
    assert(bottom <= vh);
}

}

int main() {
    test_default_map_layout();
    test_tile_mutation();
    test_coordinate_conversion();
    test_fit_to_viewport();

    std::cout << "All Map tests passed!\n";
    return 0;
}
