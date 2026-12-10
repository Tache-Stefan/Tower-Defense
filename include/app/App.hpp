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
        bool has_selected_tile = false;
        game::GridCoord selected_tile = {0, 0};
        bool show_debug_overlay = false;
        render::DebugOverlayState debug_state;
        bool should_quit = false;

        void run();

        void init();
        void shutdown();
        void update(float frame_dt);
        void handle_world_input();
        void clear_selection() noexcept;
        void render_frame();
        void render_ui();
        void handle_tile_panel_action(render::TilePanelAction action);
        void handle_debug_overlay_action(const render::DebugOverlayAction& action);
        void handle_modal_action(render::ModalAction action);
    };

}
