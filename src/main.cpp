#include <algorithm>
#include <cstdio>

#include "Config.hpp"
#include "game/GameSession.hpp"
#include "Localization.hpp"

#include "imgui.h"
#include "raylib.h"
#include "rlImGui.h"

namespace {

enum class AppState {
    MainMenu,
    Playing,
    Benchmark,
    Victory,
    GameOver
};

struct App {
    AppState state = AppState::MainMenu;
    loc::Language language = loc::Language::English;
    game::GameSession session;
    bool should_quit = false;
};

void load_ui_font() {
    ImGuiIO& io = ImGui::GetIO();
    ImFont* base_font = nullptr;

    if (FileExists(config::BASE_FONT_PATH)) {
        base_font = io.Fonts->AddFontFromFileTTF(config::BASE_FONT_PATH, config::UI_FONT_SIZE);
        if (base_font != nullptr) {
            io.FontDefault = base_font;
            TraceLog(LOG_INFO, "Loaded base UI font: %s", config::BASE_FONT_PATH);
        }
    } else {
        TraceLog(LOG_WARNING, "Base UI font not found: %s", config::BASE_FONT_PATH);
    }

    if (FileExists(config::CJK_FONT_PATH)) {
        ImFontConfig cfg;
        cfg.MergeMode = (base_font != nullptr);
        ImFont* cjk_font = io.Fonts->AddFontFromFileTTF(config::CJK_FONT_PATH, config::UI_FONT_SIZE, &cfg);
        if (cjk_font != nullptr) {
            if (base_font == nullptr) {
                io.FontDefault = cjk_font;
            }
            TraceLog(LOG_INFO, "Loaded CJK UI font (merged=%d): %s", cfg.MergeMode ? 1 : 0, config::CJK_FONT_PATH);
        }
    } else {
        TraceLog(LOG_WARNING, "CJK UI font not found: %s; Kanji glyphs will not render.", config::CJK_FONT_PATH);
    }
}

void begin_centered_window(const char* id, const float width, const float height) {
    const ImVec2 center(static_cast<float>(GetScreenWidth()) * 0.5f,
                        static_cast<float>(GetScreenHeight()) * 0.5f);
    ImGui::SetNextWindowPos(center, ImGuiCond_Always, ImVec2(0.5f, 0.5f));
    ImGui::SetNextWindowSize(ImVec2(width, height), ImGuiCond_Always);

    const ImGuiWindowFlags flags =
        ImGuiWindowFlags_NoResize |
        ImGuiWindowFlags_NoMove |
        ImGuiWindowFlags_NoCollapse |
        ImGuiWindowFlags_NoTitleBar;
    ImGui::Begin(id, nullptr, flags);
}

void draw_language_selector(loc::Language& language) {
    const char* label = loc::text(language, loc::TextId::LanguageLabel);
    const char* preview = loc::language_name(language);

    ImGui::SetNextItemWidth(-1.0f);
    if (ImGui::BeginCombo("##LanguageSelector", preview)) {
        for (size_t i = 0; i < loc::LANGUAGE_COUNT; ++i) {
            const auto candidate = static_cast<loc::Language>(i);
            const bool selected = (candidate == language);
            if (ImGui::Selectable(loc::language_name(candidate), selected)) {
                language = candidate;
            }
            if (selected) {
                ImGui::SetItemDefaultFocus();
            }
        }
        ImGui::EndCombo();
    }
    ImGui::TextDisabled("%s", label);
}

void draw_main_menu(App& app) {
    begin_centered_window("##MainMenu", config::ui::MAIN_MENU_WIDTH, config::ui::MAIN_MENU_HEIGHT);

    const char* title = loc::text(app.language, loc::TextId::GameTitle);
    const float title_width = ImGui::CalcTextSize(title).x;
    ImGui::SetCursorPosX((ImGui::GetWindowWidth() - title_width) * 0.5f);
    ImGui::TextUnformatted(title);

    ImGui::Spacing();
    ImGui::Separator();
    ImGui::Spacing();

    const ImVec2 button_size(-1.0f, config::ui::MENU_BUTTON_HEIGHT);
    if (ImGui::Button(loc::text(app.language, loc::TextId::Play), button_size)) {
        app.session.reset();
        app.state = AppState::Playing;
    }

    ImGui::Spacing();
    if (ImGui::Button(loc::text(app.language, loc::TextId::Benchmark), button_size)) {
        app.state = AppState::Benchmark;
    }

    ImGui::Spacing();
    ImGui::Separator();
    ImGui::Spacing();

    draw_language_selector(app.language);

    ImGui::Spacing();
    if (ImGui::Button(loc::text(app.language, loc::TextId::Quit), button_size)) {
        app.should_quit = true;
    }

    ImGui::End();
}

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

void draw_map(const game::Map& map) {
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
        DrawCircleLines(static_cast<int>(spawn.x), static_cast<int>(spawn.y), radius, to_raylib(config::colors::SPAWN_OUTLINE));

        DrawCircleV(Vector2{base.x, base.y}, radius, to_raylib(config::colors::BASE_FILL));
        DrawCircleLines(static_cast<int>(base.x), static_cast<int>(base.y), radius, to_raylib(config::colors::BASE_OUTLINE));
    }

    // 4. Draw hovered tile highlight
    if (!ImGui::GetIO().WantCaptureMouse) {
        const Vector2 mouse = GetMousePosition();
        game::GridCoord hovered;
        if (map.screen_to_grid(mouse.x, mouse.y, hovered)) {
            const Rectangle rect = tile_rect(map, hovered.col, hovered.row);
            const bool buildable = map.can_build(hovered.col, hovered.row);
            const Color fill = to_raylib(buildable ? config::colors::HOVER_VALID_FILL : config::colors::HOVER_INVALID_FILL);
            const Color border = to_raylib(buildable ? config::colors::HOVER_VALID_BORDER : config::colors::HOVER_INVALID_BORDER);
            DrawRectangleRec(rect, fill);
            DrawRectangleLinesEx(rect, 2.0f, border);
        }
    }
}

void draw_enemies(const game::GameSession& session) {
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
        DrawCircleLines(static_cast<int>(screen.x), static_cast<int>(screen.y), radius,
                        to_raylib(config::colors::ENEMY_OUTLINE));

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

void draw_playing_top_bar(App& app) {
    ImGui::SetNextWindowPos(ImVec2(0.0f, 0.0f), ImGuiCond_Always);
    ImGui::SetNextWindowSize(ImVec2(static_cast<float>(GetScreenWidth()), config::TOP_BAR_HEIGHT), ImGuiCond_Always);

    const ImGuiWindowFlags flags =
        ImGuiWindowFlags_NoResize |
        ImGuiWindowFlags_NoMove |
        ImGuiWindowFlags_NoCollapse |
        ImGuiWindowFlags_NoTitleBar |
        ImGuiWindowFlags_NoScrollbar;

    ImGui::Begin("##PlayingTopBar", nullptr, flags);

    if (ImGui::Button(loc::text(app.language, loc::TextId::BackToMenu))) {
        app.state = AppState::MainMenu;
    }

    ImGui::SameLine(0.0f, 24.0f);
    ImGui::Text("%s: %d", loc::text(app.language, loc::TextId::HudBaseHp), app.session.base_hp);

    ImGui::SameLine(0.0f, 20.0f);
    ImGui::Text("%s: %d", loc::text(app.language, loc::TextId::HudGold), app.session.gold);

    ImGui::SameLine(0.0f, 20.0f);
    ImGui::Text("%s: %d / %d",
                loc::text(app.language, loc::TextId::HudWave),
                app.session.current_wave,
                app.session.total_waves);

    ImGui::SameLine(0.0f, 24.0f);
    ImGui::BeginDisabled(!app.session.can_start_wave());
    if (ImGui::Button(loc::text(app.language, loc::TextId::StartWave))) {
        app.session.start_next_wave();
    }
    ImGui::EndDisabled();

    ImGui::SameLine(0.0f, 12.0f);
    const char* speed_label = loc::text(app.language, loc::TextId::HudSpeed);
    char speed_buf[64];
    std::snprintf(speed_buf, sizeof(speed_buf), "%s: %s###SpeedToggle",
                  speed_label,
                  app.session.is_fast_forward() ? "2x" : "1x");
    if (ImGui::Button(speed_buf)) {
        app.session.toggle_fast_forward();
    }

    ImGui::End();
}

void draw_placeholder_screen(App& app, const loc::TextId title_id, const loc::TextId body_id, const bool show_restart) {
    begin_centered_window("##Screen", config::ui::MODAL_WIDTH, config::ui::MODAL_HEIGHT);

    ImGui::TextUnformatted(loc::text(app.language, title_id));
    ImGui::Separator();
    ImGui::Spacing();
    ImGui::TextWrapped("%s", loc::text(app.language, body_id));
    ImGui::Spacing();
    ImGui::Spacing();

    const ImVec2 button_size(-1.0f, config::ui::MODAL_BUTTON_HEIGHT);
    if (show_restart) {
        if (ImGui::Button(loc::text(app.language, loc::TextId::Restart), button_size)) {
            app.session.reset();
            app.state = AppState::Playing;
        }
        ImGui::Spacing();
    }

    if (ImGui::Button(loc::text(app.language, loc::TextId::BackToMenu), button_size)) {
        app.state = AppState::MainMenu;
    }

    ImGui::End();
}

}

int main() {
    SetConfigFlags(FLAG_WINDOW_RESIZABLE);
    InitWindow(config::WINDOW_WIDTH, config::WINDOW_HEIGHT, config::WINDOW_TITLE);
    SetExitKey(KEY_NULL);
    SetTargetFPS(config::TARGET_FPS);

    rlImGuiBeginInitImGui();
    ImGui::StyleColorsDark();
    load_ui_font();
    rlImGuiEndInitImGui();

    App app;

    while (!WindowShouldClose() && !app.should_quit) {
        if (app.state == AppState::Playing) {
            app.session.update(GetFrameTime());
            if (app.session.is_game_over()) {
                app.state = AppState::GameOver;
            } else if (app.session.is_victory()) {
                app.state = AppState::Victory;
            }
        }

        BeginDrawing();
        ClearBackground(to_raylib(config::colors::BACKGROUND));

        if (app.state == AppState::Playing) {
            app.session.map.fit_to_viewport(
                static_cast<float>(GetScreenWidth()),
                static_cast<float>(GetScreenHeight())
            );
            draw_map(app.session.map);
            draw_enemies(app.session);
        }

        rlImGuiBegin();
        switch (app.state) {
            case AppState::MainMenu:
                draw_main_menu(app);
                break;
            case AppState::Playing:
                draw_playing_top_bar(app);
                break;
            case AppState::Benchmark:
                draw_placeholder_screen(app, loc::TextId::BenchmarkTitle, loc::TextId::BenchmarkPlaceholder, false);
                break;
            case AppState::Victory:
                draw_placeholder_screen(app, loc::TextId::VictoryTitle, loc::TextId::VictoryPlaceholder, true);
                break;
            case AppState::GameOver:
                draw_placeholder_screen(app, loc::TextId::GameOverTitle, loc::TextId::GameOverPlaceholder, true);
                break;
        }
        rlImGuiEnd();

        EndDrawing();
    }

    rlImGuiShutdown();
    CloseWindow();
    return 0;
}
