#include "render/WorldRenderer.hpp"

#include <algorithm>
#include <cstddef>

#include "Config.hpp"
#include "ecs/Components.hpp"
#include "ecs/Registry.hpp"
#include "game/EnemySystems.hpp"
#include "game/TowerSystems.hpp"
#include "raylib.h"

namespace render {

namespace {

constexpr Color to_raylib(const config::RGBA c) noexcept {
    return Color{c.r, c.g, c.b, c.a};
}

Color tile_color(const game::TileType type, const int col, const int row) {
    const bool alt = ((col + row) % 2) != 0;
    switch (type) {
        case game::TileType::Path:
            return to_raylib(config::colors::TILE_PATH);
        case game::TileType::Buildable:
            return to_raylib(alt ? config::colors::TILE_BUILDABLE_ALT : config::colors::TILE_BUILDABLE);
        case game::TileType::Occupied:
            return to_raylib(config::colors::TILE_OCCUPIED);
        case game::TileType::Blocked:
            return to_raylib(config::colors::TILE_BLOCKED);
    }
    return to_raylib(config::colors::TILE_BLOCKED);
}

constexpr Rectangle tile_rect(const game::Map& map, const int col, const int row) noexcept {
    return Rectangle{
        map.origin_x + static_cast<float>(col) * map.tile_size,
        map.origin_y + static_cast<float>(row) * map.tile_size,
        map.tile_size,
        map.tile_size
    };
}

}

void WorldRenderer::clear_background() const {
    ClearBackground(to_raylib(config::colors::BACKGROUND));
}

void WorldRenderer::draw_world(const game::GameSession& session,
                               const game::GridCoord* hovered_tile,
                               const game::GridCoord* selected_tile) const {
    draw_map(session.map, hovered_tile);
    draw_towers(session, selected_tile);
    draw_enemies(session);
    draw_projectiles(session);
}

void WorldRenderer::draw_map(const game::Map& map,
                             const game::GridCoord* hovered_tile) const {
    const float ts = map.tile_size;

    // 1. Draw tile fills and grid outlines
    for (int row = 0; row < map.rows; ++row) {
        for (int col = 0; col < map.cols; ++col) {
            const game::TileType type = map.tile_at(col, row);
            const Rectangle rect = tile_rect(map, col, row);

            DrawRectangleRec(rect, tile_color(type, col, row));

            if (type == game::TileType::Blocked) {
                const float inset = ts * 0.2f;
                DrawRectangleRec(
                    Rectangle{rect.x + inset, rect.y + inset, ts - 2.0f * inset, ts - 2.0f * inset},
                    to_raylib(config::colors::TILE_BLOCKED_INSET)
                );
            }

            DrawRectangleLinesEx(rect, 1.0f, to_raylib(config::colors::GRID_LINE));
        }
    }

    // 2. Draw waypoint centerline
    for (size_t i = 0; i + 1 < map.waypoints.size(); ++i) {
        const game::Vec2 a = map.waypoint_world_pos(i);
        const game::Vec2 b = map.waypoint_world_pos(i + 1);
        DrawLineEx(
            Vector2{a.x, a.y},
            Vector2{b.x, b.y},
            std::max(2.0f, ts * 0.08f),
            to_raylib(config::colors::PATH_CENTERLINE)
        );
    }

    // 3. Draw Spawn and Base markers
    if (map.waypoints.size() >= 2) {
        const game::Vec2 spawn = map.waypoint_world_pos(0);
        const game::Vec2 base = map.waypoint_world_pos(map.waypoints.size() - 1);
        const float radius = ts * 0.30f;

        DrawCircleV(Vector2{spawn.x, spawn.y}, radius, to_raylib(config::colors::SPAWN_FILL));
        DrawCircleLines(static_cast<int>(spawn.x), static_cast<int>(spawn.y), radius,
                        to_raylib(config::colors::SPAWN_OUTLINE));

        DrawCircleV(Vector2{base.x, base.y}, radius, to_raylib(config::colors::BASE_FILL));
        DrawCircleLines(static_cast<int>(base.x), static_cast<int>(base.y), radius,
                        to_raylib(config::colors::BASE_OUTLINE));
    }

    // 4. Draw hovered tile highlight
    if (hovered_tile != nullptr && map.in_bounds(hovered_tile->col, hovered_tile->row)) {
        const Rectangle rect = tile_rect(map, hovered_tile->col, hovered_tile->row);
        const bool buildable = map.can_build(hovered_tile->col, hovered_tile->row);
        const Color fill = to_raylib(buildable ? config::colors::HOVER_VALID_FILL
                                               : config::colors::HOVER_INVALID_FILL);
        const Color border = to_raylib(buildable ? config::colors::HOVER_VALID_BORDER
                                                 : config::colors::HOVER_INVALID_BORDER);
        DrawRectangleRec(rect, fill);
        DrawRectangleLinesEx(rect, 2.0f, border);
    }
}

void WorldRenderer::draw_towers(const game::GameSession& session,
                                const game::GridCoord* selected_tile) const {
    const ecs::Registry& reg = session.registry;
    const game::Map& map = session.map;
    const float ts = map.tile_size;

    // 1. Draw selected tile border & range circle (if a tower is selected)
    if (selected_tile != nullptr && map.in_bounds(selected_tile->col, selected_tile->row)) {
        const Rectangle sel_rect = tile_rect(map, selected_tile->col, selected_tile->row);
        DrawRectangleLinesEx(sel_rect, 2.5f, to_raylib(config::colors::TOWER_RANGE_BORDER));

        const ecs::Entity sel_entity = session.tower_at(selected_tile->col, selected_tile->row);
        if (sel_entity != ecs::INVALID_ENTITY) {
            const ecs::Tower* sel_tower = reg.towers.try_get(sel_entity);
            const ecs::Position* sel_pos = reg.positions.try_get(sel_entity);
            if (sel_tower != nullptr && sel_pos != nullptr) {
                const game::Vec2 screen = map.grid_to_screen(sel_pos->x, sel_pos->y);
                const float range_px = sel_tower->range * ts;
                DrawCircleV(Vector2{screen.x, screen.y}, range_px, to_raylib(config::colors::TOWER_RANGE_FILL));
                DrawCircleLines(static_cast<int>(screen.x), static_cast<int>(screen.y), range_px,
                                to_raylib(config::colors::TOWER_RANGE_BORDER));
            }
        }
    }

    // 2. Draw tower bodies & level pips
    const Color outline = to_raylib(config::colors::TOWER_OUTLINE);
    for (size_t i = 0; i < reg.towers.size(); ++i) {
        const ecs::Entity entity = reg.towers.entity_at(i);
        const ecs::Tower& tower = reg.towers.component_at(i);
        const ecs::Position* pos = reg.positions.try_get(entity);
        if (pos == nullptr) continue;

        const game::Vec2 screen = map.grid_to_screen(pos->x, pos->y);
        const Vector2 center{screen.x, screen.y};
        const config::TowerArchetype& stats = game::tower_archetype(tower.type);
        const Color fill = to_raylib(stats.color);

        switch (tower.type) {
            case ecs::TowerType::Basic: {
                const float half = ts * 0.30f;
                const Rectangle base{screen.x - half, screen.y - half, half * 2.0f, half * 2.0f};
                DrawRectangleRec(base, fill);
                DrawRectangleLinesEx(base, 2.0f, outline);
                DrawCircleV(center, ts * 0.14f, outline);
                break;
            }
            case ecs::TowerType::Slow: {
                const float radius = ts * 0.34f;
                DrawPoly(center, 6, radius, 0.0f, fill);
                DrawPolyLinesEx(center, 6, radius, 0.0f, 2.0f, outline);
                DrawCircleLines(static_cast<int>(screen.x), static_cast<int>(screen.y),
                                ts * 0.16f, outline);
                break;
            }
            case ecs::TowerType::Bomb: {
                const float radius = ts * 0.34f;
                DrawPoly(center, 8, radius, 22.5f, fill);
                DrawPolyLinesEx(center, 8, radius, 22.5f, 2.0f, outline);
                DrawCircleV(center, ts * 0.16f, outline);
                break;
            }
        }

        // Level pips along bottom of tile
        if (tower.level > 0) {
            const float pip_r = std::max(2.0f, ts * 0.055f);
            const float pip_spacing = pip_r * 3.0f;
            const float start_x = screen.x - static_cast<float>(tower.level - 1) * pip_spacing * 0.5f;
            const float pip_y = screen.y + ts * 0.38f;
            for (int lvl = 0; lvl < tower.level; ++lvl) {
                const float px = start_x + static_cast<float>(lvl) * pip_spacing;
                DrawCircleV(Vector2{px, pip_y}, pip_r, WHITE);
                DrawCircleLines(static_cast<int>(px), static_cast<int>(pip_y), pip_r, outline);
            }
        }
    }
}

void WorldRenderer::draw_enemies(const game::GameSession& session) const {
    const ecs::Registry& reg = session.registry;
    const game::Map& map = session.map;
    const float ts = map.tile_size;

    for (size_t i = 0; i < reg.enemies.size(); ++i) {
        const ecs::Entity entity = reg.enemies.entity_at(i);
        const ecs::Enemy& enemy = reg.enemies.component_at(i);
        const ecs::Position* pos = reg.positions.try_get(entity);
        if (pos == nullptr) continue;

        const game::Vec2 screen = map.grid_to_screen(pos->x, pos->y);
        const config::EnemyArchetype& stats = game::enemy_archetype(enemy.type);
        const float radius = stats.radius * ts;

        DrawCircleV(Vector2{screen.x, screen.y}, radius, to_raylib(stats.color));
        const Color enemy_outline = to_raylib(
            enemy.slow_timer > 0.0f ? config::colors::TOWER_SLOW : config::colors::ENEMY_OUTLINE
        );
        DrawCircleLines(static_cast<int>(screen.x), static_cast<int>(screen.y), radius, enemy_outline);

        if (const ecs::Health* health = reg.healths.try_get(entity); health != nullptr && health->max_hp > 0) {
            const float ratio = std::clamp(
                static_cast<float>(health->hp) / static_cast<float>(health->max_hp),
                0.0f,
                1.0f
            );
            const float bar_w = radius * 2.0f;
            const float bar_h = std::max(3.0f, ts * 0.08f);
            const float bar_x = screen.x - bar_w * 0.5f;
            const float bar_y = screen.y - radius - bar_h - 4.0f;

            DrawRectangleRec(Rectangle{bar_x, bar_y, bar_w, bar_h}, to_raylib(config::colors::HP_BAR_BG));
            DrawRectangleRec(Rectangle{bar_x, bar_y, bar_w * ratio, bar_h}, to_raylib(config::colors::HP_BAR_FILL));
        }
    }
}

void WorldRenderer::draw_projectiles(const game::GameSession& session) const {
    const ecs::Registry& reg = session.registry;
    const game::Map& map = session.map;
    const float ts = map.tile_size;
    const Color outline = to_raylib(config::colors::TOWER_OUTLINE);

    for (size_t i = 0; i < reg.projectiles.size(); ++i) {
        const ecs::Entity entity = reg.projectiles.entity_at(i);
        const ecs::Projectile& proj = reg.projectiles.component_at(i);
        const ecs::Position* pos = reg.positions.try_get(entity);
        if (pos == nullptr) continue;

        const game::Vec2 screen = map.grid_to_screen(pos->x, pos->y);
        const bool is_bomb = (proj.source_type == ecs::TowerType::Bomb);
        const float radius = std::max(3.0f, ts * (is_bomb ? 0.13f : 0.08f));
        const Color fill = to_raylib(is_bomb ? config::colors::PROJECTILE_BOMB
                                             : config::colors::PROJECTILE_BASIC);

        DrawCircleV(Vector2{screen.x, screen.y}, radius, fill);
        DrawCircleLines(static_cast<int>(screen.x), static_cast<int>(screen.y), radius, outline);
    }
}

}
