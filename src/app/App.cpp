#include "app/App.hpp"

#include "Config.hpp"
#include "imgui.h"
#include "raylib.h"
#include "rlImGui.h"

namespace app {

namespace {

bool get_hovered_tile(const game::Map& map, game::GridCoord& out) {
    if (ImGui::GetIO().WantCaptureMouse) {
        return false;
    }

    const Vector2 mouse = GetMousePosition();
    return map.screen_to_grid(mouse.x, mouse.y, out);
}

}

void App::run() {
    init();

    while (!WindowShouldClose() && !should_quit) {
        update(GetFrameTime());
        render_frame();
    }

    shutdown();
}

void App::init() {
    SetConfigFlags(FLAG_WINDOW_RESIZABLE);
    InitWindow(config::WINDOW_WIDTH, config::WINDOW_HEIGHT, config::WINDOW_TITLE);
    SetExitKey(KEY_NULL);
    SetTargetFPS(config::TARGET_FPS);

    rlImGuiBeginInitImGui();
    ImGui::StyleColorsDark();
    ui_renderer.load_fonts();
    rlImGuiEndInitImGui();
}

void App::shutdown() {
    rlImGuiShutdown();
    CloseWindow();
}

void App::update(const float frame_dt) {
    if (state != AppState::Playing) return;

    session.map.fit_to_viewport(
        static_cast<float>(GetScreenWidth()),
        static_cast<float>(GetScreenHeight())
    );
    handle_world_input();

    session.update(frame_dt);
    if (session.is_game_over()) {
        clear_selection();
        show_debug_overlay = false;
        state = AppState::GameOver;
    } else if (session.is_victory()) {
        clear_selection();
        show_debug_overlay = false;
        state = AppState::Victory;
    }
}

void App::handle_world_input() {
    if (IsKeyPressed(KEY_F1)) {
        show_debug_overlay = !show_debug_overlay;
    }

    if (IsKeyPressed(KEY_ESCAPE)) {
        clear_selection();
        return;
    }

    if (ImGui::GetIO().WantCaptureMouse) {
        return;
    }

    if (IsMouseButtonPressed(MOUSE_BUTTON_RIGHT)) {
        clear_selection();
        return;
    }

    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
        const Vector2 mouse = GetMousePosition();
        game::GridCoord clicked;
        if (session.map.screen_to_grid(mouse.x, mouse.y, clicked)) {
            const game::TileType type = session.map.tile_at(clicked.col, clicked.row);
            if (type == game::TileType::Buildable || type == game::TileType::Occupied) {
                selected_tile = clicked;
                has_selected_tile = true;
            } else {
                clear_selection();
            }
        } else {
            clear_selection();
        }
    }
}

void App::clear_selection() noexcept {
    has_selected_tile = false;
}

void App::render_frame() {
    BeginDrawing();
    world_renderer.clear_background();

    if (state == AppState::Playing) {
        session.map.fit_to_viewport(
            static_cast<float>(GetScreenWidth()),
            static_cast<float>(GetScreenHeight())
        );
        game::GridCoord hovered;
        const bool has_hovered = get_hovered_tile(session.map, hovered);
        world_renderer.draw_world(
            session,
            has_hovered ? &hovered : nullptr,
            has_selected_tile ? &selected_tile : nullptr
        );
    }

    rlImGuiBegin();
    render_ui();
    rlImGuiEnd();

    EndDrawing();
}

void App::render_ui() {
    switch (state) {
        case AppState::MainMenu:
            switch (ui_renderer.draw_main_menu(language)) {
                case render::MainMenuAction::Play:
                    session.reset();
                    clear_selection();
                    state = AppState::Playing;
                    break;
                case render::MainMenuAction::Benchmark:
                    clear_selection();
                    state = AppState::Benchmark;
                    break;
                case render::MainMenuAction::Quit:
                    should_quit = true;
                    break;
                case render::MainMenuAction::None:
                    break;
            }
            break;

        case AppState::Playing:
            switch (ui_renderer.draw_playing_top_bar(language, session)) {
                case render::TopBarAction::BackToMenu:
                    clear_selection();
                    show_debug_overlay = false;
                    state = AppState::MainMenu;
                    break;
                case render::TopBarAction::StartWave:
                    session.start_next_wave();
                    break;
                case render::TopBarAction::ToggleSpeed:
                    session.toggle_fast_forward();
                    break;
                case render::TopBarAction::None:
                    break;
            }
            if (has_selected_tile) {
                handle_tile_panel_action(
                    ui_renderer.draw_tile_panel(language, session, selected_tile)
                );
            }
            if (show_debug_overlay) {
                handle_debug_overlay_action(
                    ui_renderer.draw_debug_overlay(language, session, debug_state, show_debug_overlay)
                );
            }
            break;

        case AppState::Benchmark:
            handle_modal_action(
                ui_renderer.draw_modal_screen(
                    language,
                    loc::TextId::BenchmarkTitle,
                    loc::TextId::BenchmarkPlaceholder,
                    false
                )
            );
            break;

        case AppState::Victory:
            handle_modal_action(
                ui_renderer.draw_modal_screen(
                    language,
                    loc::TextId::VictoryTitle,
                    loc::TextId::VictoryPlaceholder,
                    true
                )
            );
            break;

        case AppState::GameOver:
            handle_modal_action(
                ui_renderer.draw_modal_screen(
                    language,
                    loc::TextId::GameOverTitle,
                    loc::TextId::GameOverPlaceholder,
                    true
                )
            );
            break;
    }
}

void App::handle_tile_panel_action(const render::TilePanelAction action) {
    if (!has_selected_tile) return;

    switch (action) {
        case render::TilePanelAction::BuildBasic:
            if (session.build_tower(selected_tile.col, selected_tile.row, ecs::TowerType::Basic) != ecs::INVALID_ENTITY) {
                clear_selection();
            }
            break;
        case render::TilePanelAction::BuildSlow:
            if (session.build_tower(selected_tile.col, selected_tile.row, ecs::TowerType::Slow) != ecs::INVALID_ENTITY) {
                clear_selection();
            }
            break;
        case render::TilePanelAction::BuildBomb:
            if (session.build_tower(selected_tile.col, selected_tile.row, ecs::TowerType::Bomb) != ecs::INVALID_ENTITY) {
                clear_selection();
            }
            break;
        case render::TilePanelAction::Upgrade:
            session.upgrade_tower(session.tower_at(selected_tile.col, selected_tile.row));
            break;
        case render::TilePanelAction::Sell:
            if (session.sell_tower(session.tower_at(selected_tile.col, selected_tile.row))) {
                clear_selection();
            }
            break;
        case render::TilePanelAction::CycleTargeting:
            session.cycle_tower_targeting(session.tower_at(selected_tile.col, selected_tile.row));
            break;
        case render::TilePanelAction::Close:
            clear_selection();
            break;
        case render::TilePanelAction::None:
            break;
    }
}

void App::handle_debug_overlay_action(const render::DebugOverlayAction& action) {
    switch (action.type) {
        case render::DebugOverlayActionType::SpawnEnemies:
            session.spawn_debug_enemies(action.enemy_type, action.amount);
            break;
        case render::DebugOverlayActionType::AddGold:
            session.add_gold(action.amount);
            break;
        case render::DebugOverlayActionType::AddHp:
            session.add_base_hp(action.amount);
            break;
        case render::DebugOverlayActionType::TriggerNextWave:
            session.trigger_next_wave();
            break;
        case render::DebugOverlayActionType::ClearAllEnemies:
            session.clear_all_enemies();
            break;
        case render::DebugOverlayActionType::None:
            break;
    }
}

void App::handle_modal_action(const render::ModalAction action) {
    switch (action) {
        case render::ModalAction::Restart:
            session.reset();
            clear_selection();
            show_debug_overlay = false;
            state = AppState::Playing;
            break;
        case render::ModalAction::BackToMenu:
            clear_selection();
            show_debug_overlay = false;
            state = AppState::MainMenu;
            break;
        case render::ModalAction::None:
            break;
    }
}

}
