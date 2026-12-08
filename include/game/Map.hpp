#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>

#include "Config.hpp"
#include "core/Vector.hpp"

namespace game {

    enum class TileType : uint8_t {
        Path = 0,
        Buildable,
        Occupied,
        Blocked
    };

    struct GridCoord {
        int col = 0;
        int row = 0;

        constexpr bool operator==(const GridCoord& other) const noexcept {
            return col == other.col && row == other.row;
        }

        constexpr bool operator!=(const GridCoord& other) const noexcept {
            return !(*this == other);
        }
    };

    struct Vec2 {
        float x = 0.0f;
        float y = 0.0f;
    };

    struct Map {
        static constexpr int DEFAULT_COLS = config::MAP_COLS;
        static constexpr int DEFAULT_ROWS = config::MAP_ROWS;
        static constexpr float DEFAULT_TILE_SIZE = config::MAP_DEFAULT_TILE_SIZE;

        int cols = 0;
        int rows = 0;
        float tile_size = DEFAULT_TILE_SIZE;
        float origin_x = 0.0f;
        float origin_y = 0.0f;

        my_std::Vector<TileType> tiles;
        my_std::Vector<GridCoord> waypoints;

        static Map create_default() {
            Map map;
            map.init(DEFAULT_COLS, DEFAULT_ROWS, DEFAULT_TILE_SIZE);

            // Hardcoded S-shaped path from left spawn to right base
            constexpr GridCoord path_points[] = {
                {0, 2},
                {4, 2},
                {4, 6},
                {10, 6},
                {10, 2},
                {13, 2},
                {13, 6},
                {15, 6}
            };

            constexpr size_t point_count = sizeof(path_points) / sizeof(path_points[0]);
            for (size_t i = 0; i < point_count; ++i) {
                map.waypoints.push_back(path_points[i]);
            }

            for (size_t i = 0; i + 1 < point_count; ++i) {
                map.carve_path_segment(path_points[i], path_points[i + 1]);
            }

            constexpr GridCoord blocked_tiles[] = {
                {2, 0},
                {7, 4},
                {8, 4},
                {14, 0},
                {1, 7}
            };

            for (const GridCoord& coord : blocked_tiles) {
                map.set_tile(coord.col, coord.row, TileType::Blocked);
            }

            return map;
        }

        bool in_bounds(const int col, const int row) const noexcept {
            return col >= 0 && col < cols && row >= 0 && row < rows;
        }

        TileType tile_at(const int col, const int row) const noexcept {
            if (!in_bounds(col, row)) return TileType::Blocked;
            return tiles[static_cast<size_t>(row) * static_cast<size_t>(cols) + static_cast<size_t>(col)];
        }

        bool set_tile(const int col, const int row, const TileType type) noexcept {
            if (!in_bounds(col, row)) return false;
            tiles[static_cast<size_t>(row) * static_cast<size_t>(cols) + static_cast<size_t>(col)] = type;
            return true;
        }

        bool can_build(const int col, const int row) const noexcept {
            return tile_at(col, row) == TileType::Buildable;
        }

        Vec2 tile_center_grid(const int col, const int row) const noexcept {
            return Vec2{
                static_cast<float>(col) + 0.5f,
                static_cast<float>(row) + 0.5f
            };
        }

        Vec2 grid_to_screen(const float grid_x, const float grid_y) const noexcept {
            return Vec2{
                origin_x + grid_x * tile_size,
                origin_y + grid_y * tile_size
            };
        }

        Vec2 grid_to_screen(const Vec2 grid_pos) const noexcept {
            return grid_to_screen(grid_pos.x, grid_pos.y);
        }

        Vec2 tile_center(const int col, const int row) const noexcept {
            return grid_to_screen(tile_center_grid(col, row));
        }

        Vec2 waypoint_grid_pos(const size_t index) const noexcept {
            if (index >= waypoints.size()) return Vec2{0.0f, 0.0f};
            return tile_center_grid(waypoints[index].col, waypoints[index].row);
        }

        Vec2 waypoint_world_pos(const size_t index) const noexcept {
            if (index >= waypoints.size()) return Vec2{origin_x, origin_y};
            return tile_center(waypoints[index].col, waypoints[index].row);
        }

        bool screen_to_grid(const float screen_x, const float screen_y, GridCoord& out) const noexcept {
            if (tile_size <= 0.0f) return false;

            const int col = static_cast<int>(std::floor((screen_x - origin_x) / tile_size));
            const int row = static_cast<int>(std::floor((screen_y - origin_y) / tile_size));
            if (!in_bounds(col, row)) return false;

            out = GridCoord{col, row};
            return true;
        }

        void fit_to_viewport(const float viewport_w, const float viewport_h,
                             const float top_margin = config::TOP_BAR_HEIGHT,
                             const float padding = config::MAP_VIEWPORT_PADDING) noexcept {
            if (cols <= 0 || rows <= 0) return;

            const float avail_w = std::max(1.0f, viewport_w - 2.0f * padding);
            const float avail_h = std::max(1.0f, viewport_h - top_margin - 2.0f * padding);

            const float tile_w = avail_w / static_cast<float>(cols);
            const float tile_h = avail_h / static_cast<float>(rows);
            tile_size = std::max(config::MAP_MIN_TILE_SIZE, std::floor(std::min(tile_w, tile_h)));

            const float map_w = tile_size * static_cast<float>(cols);
            const float map_h = tile_size * static_cast<float>(rows);
            origin_x = std::floor((viewport_w - map_w) * 0.5f);
            origin_y = std::floor(top_margin + padding + (avail_h - map_h) * 0.5f);
        }

    private:
        void init(const int num_cols, const int num_rows, const float size,
                  const float ox = 0.0f, const float oy = 0.0f) {
            cols = num_cols > 0 ? num_cols : 0;
            rows = num_rows > 0 ? num_rows : 0;
            tile_size = size > 0.0f ? size : DEFAULT_TILE_SIZE;
            origin_x = ox;
            origin_y = oy;

            tiles.clear();
            tiles.resize(static_cast<size_t>(cols) * static_cast<size_t>(rows), TileType::Buildable);
            waypoints.clear();
        }

        void carve_path_segment(const GridCoord from, const GridCoord to) noexcept {
            int col = from.col;
            int row = from.row;
            const int dcol = (to.col > from.col) ? 1 : (to.col < from.col ? -1 : 0);
            const int drow = (to.row > from.row) ? 1 : (to.row < from.row ? -1 : 0);

            set_tile(col, row, TileType::Path);
            while (col != to.col || row != to.row) {
                if (col != to.col) col += dcol;
                if (row != to.row) row += drow;
                set_tile(col, row, TileType::Path);
            }
        }
    };

}
