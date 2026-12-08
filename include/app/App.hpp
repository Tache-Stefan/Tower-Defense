#pragma once

#include "Localization.hpp"
#include "game/GameSession.hpp"
#include "render/UiRenderer.hpp"
#include "render/WorldRenderer.hpp"

namespace app {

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
        render::WorldRenderer world_renderer;
        render::UiRenderer ui_renderer;
        bool should_quit = false;

        void run();

        void init();
        void shutdown();
        void update(float frame_dt);
        void render_frame();
        void render_ui();
        void handle_modal_action(render::ModalAction action);
    };

}
