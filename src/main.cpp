#include "Config.hpp"
#include "Localization.hpp"
#include "game/GameSession.hpp"
#include "render/UiRenderer.hpp"
#include "render/WorldRenderer.hpp"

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

bool get_hovered_tile(const game::Map& map, game::GridCoord& out) {
    if (ImGui::GetIO().WantCaptureMouse) {
        return false;
    }

    const Vector2 mouse = GetMousePosition();
    return map.screen_to_grid(mouse.x, mouse.y, out);
}

void handle_modal_action(App& app, const render::ModalAction action) {
    switch (action) {
        case render::ModalAction::Restart:
            app.session.reset();
            app.state = AppState::Playing;
            break;
        case render::ModalAction::BackToMenu:
            app.state = AppState::MainMenu;
            break;
        case render::ModalAction::None:
            break;
    }
}

}

int main() {
    SetConfigFlags(FLAG_WINDOW_RESIZABLE);
    InitWindow(config::WINDOW_WIDTH, config::WINDOW_HEIGHT, config::WINDOW_TITLE);
    SetExitKey(KEY_NULL);
    SetTargetFPS(config::TARGET_FPS);

    render::WorldRenderer world_renderer;
    render::UiRenderer ui_renderer;

    rlImGuiBeginInitImGui();
    ImGui::StyleColorsDark();
    ui_renderer.load_fonts();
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
        world_renderer.clear_background();

        if (app.state == AppState::Playing) {
            app.session.map.fit_to_viewport(
                static_cast<float>(GetScreenWidth()),
                static_cast<float>(GetScreenHeight())
            );
            game::GridCoord hovered;
            const bool has_hovered = get_hovered_tile(app.session.map, hovered);
            world_renderer.draw_world(app.session, has_hovered ? &hovered : nullptr);
        }

        rlImGuiBegin();
        switch (app.state) {
            case AppState::MainMenu:
                switch (ui_renderer.draw_main_menu(app.language)) {
                    case render::MainMenuAction::Play:
                        app.session.reset();
                        app.state = AppState::Playing;
                        break;
                    case render::MainMenuAction::Benchmark:
                        app.state = AppState::Benchmark;
                        break;
                    case render::MainMenuAction::Quit:
                        app.should_quit = true;
                        break;
                    case render::MainMenuAction::None:
                        break;
                }
                break;

            case AppState::Playing:
                switch (ui_renderer.draw_playing_top_bar(app.language, app.session)) {
                    case render::TopBarAction::BackToMenu:
                        app.state = AppState::MainMenu;
                        break;
                    case render::TopBarAction::StartWave:
                        app.session.start_next_wave();
                        break;
                    case render::TopBarAction::ToggleSpeed:
                        app.session.toggle_fast_forward();
                        break;
                    case render::TopBarAction::None:
                        break;
                }
                break;

            case AppState::Benchmark:
                handle_modal_action(
                    app,
                    ui_renderer.draw_modal_screen(
                        app.language,
                        loc::TextId::BenchmarkTitle,
                        loc::TextId::BenchmarkPlaceholder,
                        false
                    )
                );
                break;

            case AppState::Victory:
                handle_modal_action(
                    app,
                    ui_renderer.draw_modal_screen(
                        app.language,
                        loc::TextId::VictoryTitle,
                        loc::TextId::VictoryPlaceholder,
                        true
                    )
                );
                break;

            case AppState::GameOver:
                handle_modal_action(
                    app,
                    ui_renderer.draw_modal_screen(
                        app.language,
                        loc::TextId::GameOverTitle,
                        loc::TextId::GameOverPlaceholder,
                        true
                    )
                );
                break;
        }
        rlImGuiEnd();

        EndDrawing();
    }

    rlImGuiShutdown();
    CloseWindow();
    return 0;
}
