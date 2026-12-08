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

    session.update(frame_dt);
    if (session.is_game_over()) {
        state = AppState::GameOver;
    } else if (session.is_victory()) {
        state = AppState::Victory;
    }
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
        world_renderer.draw_world(session, has_hovered ? &hovered : nullptr);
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
                    state = AppState::Playing;
                    break;
                case render::MainMenuAction::Benchmark:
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

void App::handle_modal_action(const render::ModalAction action) {
    switch (action) {
        case render::ModalAction::Restart:
            session.reset();
            state = AppState::Playing;
            break;
        case render::ModalAction::BackToMenu:
            state = AppState::MainMenu;
            break;
        case render::ModalAction::None:
            break;
    }
}

}
