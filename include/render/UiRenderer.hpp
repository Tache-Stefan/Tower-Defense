#pragma once

#include "Localization.hpp"
#include "game/GameSession.hpp"

namespace render {

    enum class MainMenuAction {
        None,
        Play,
        Benchmark,
        Quit
    };

    enum class TopBarAction {
        None,
        BackToMenu,
        StartWave,
        ToggleSpeed
    };

    enum class ModalAction {
        None,
        Restart,
        BackToMenu
    };

    enum class TilePanelAction {
        None,
        BuildBasic,
        BuildSlow,
        BuildBomb,
        Upgrade,
        Sell,
        CycleTargeting,
        Close
    };

    struct DebugOverlayState {
        ecs::EnemyType enemy_type = ecs::EnemyType::Basic;
        int spawn_count = 1;
        int gold_amount = 100;
        int hp_amount = 10;
    };

    enum class DebugOverlayActionType {
        None,
        SpawnEnemies,
        AddGold,
        AddHp,
        TriggerNextWave,
        ClearAllEnemies
    };

    struct DebugOverlayAction {
        DebugOverlayActionType type = DebugOverlayActionType::None;
        ecs::EnemyType enemy_type = ecs::EnemyType::Basic;
        int amount = 0;
    };

    struct UiRenderer {
        void load_fonts() const;

        MainMenuAction draw_main_menu(loc::Language& language) const;
        TopBarAction draw_playing_top_bar(loc::Language language,
                                          const game::GameSession& session) const;
        TilePanelAction draw_tile_panel(loc::Language language,
                                        const game::GameSession& session,
                                        game::GridCoord tile) const;
        DebugOverlayAction draw_debug_overlay(loc::Language language,
                                              const game::GameSession& session,
                                              DebugOverlayState& state,
                                              bool& is_open) const;
        ModalAction draw_modal_screen(loc::Language language,
                                      loc::TextId title_id,
                                      loc::TextId body_id,
                                      bool show_restart) const;
    };

}
