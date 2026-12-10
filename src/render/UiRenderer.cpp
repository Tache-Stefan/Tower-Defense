#include "render/UiRenderer.hpp"

#include <algorithm>
#include <cstddef>
#include <cstdio>

#include "Config.hpp"
#include "game/TowerSystems.hpp"
#include "imgui.h"
#include "raylib.h"

namespace render {

namespace {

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

loc::TextId tower_name_id(const ecs::TowerType type) noexcept {
    switch (type) {
        case ecs::TowerType::Basic: return loc::TextId::TowerBasic;
        case ecs::TowerType::Slow:  return loc::TextId::TowerSlow;
        case ecs::TowerType::Bomb:  return loc::TextId::TowerBomb;
    }
    return loc::TextId::TowerBasic;
}

loc::TextId targeting_name_id(const ecs::TargetingPriority priority) noexcept {
    switch (priority) {
        case ecs::TargetingPriority::First:     return loc::TextId::TargetFirst;
        case ecs::TargetingPriority::Closest:   return loc::TextId::TargetClosest;
        case ecs::TargetingPriority::Strongest: return loc::TextId::TargetStrongest;
    }
    return loc::TextId::TargetFirst;
}

loc::TextId enemy_name_id(const ecs::EnemyType type) noexcept {
    switch (type) {
        case ecs::EnemyType::Basic: return loc::TextId::EnemyBasic;
        case ecs::EnemyType::Fast:  return loc::TextId::EnemyFast;
        case ecs::EnemyType::Heavy: return loc::TextId::EnemyHeavy;
    }
    return loc::TextId::EnemyBasic;
}

void draw_clamped_int_input(const char* label, const char* id, int& value) {
    char buf[96];
    std::snprintf(buf, sizeof(buf), "%s###%s", label, id);
    ImGui::InputInt(buf, &value);
    if (value < 1) {
        value = 1;
    }
}

bool draw_full_width_button(const char* label, const char* id) {
    char buf[96];
    std::snprintf(buf, sizeof(buf), "%s###%s", label, id);
    return ImGui::Button(buf, ImVec2(-1.0f, 0.0f));
}

}

void UiRenderer::load_fonts() const {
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

MainMenuAction UiRenderer::draw_main_menu(loc::Language& language) const {
    MainMenuAction action = MainMenuAction::None;

    begin_centered_window("##MainMenu", config::ui::MAIN_MENU_WIDTH, config::ui::MAIN_MENU_HEIGHT);

    const char* title = loc::text(language, loc::TextId::GameTitle);
    const float title_width = ImGui::CalcTextSize(title).x;
    ImGui::SetCursorPosX((ImGui::GetWindowWidth() - title_width) * 0.5f);
    ImGui::TextUnformatted(title);

    ImGui::Spacing();
    ImGui::Separator();
    ImGui::Spacing();

    const ImVec2 button_size(-1.0f, config::ui::MENU_BUTTON_HEIGHT);
    if (ImGui::Button(loc::text(language, loc::TextId::Play), button_size)) {
        action = MainMenuAction::Play;
    }

    ImGui::Spacing();
    if (ImGui::Button(loc::text(language, loc::TextId::Benchmark), button_size)) {
        action = MainMenuAction::Benchmark;
    }

    ImGui::Spacing();
    ImGui::Separator();
    ImGui::Spacing();

    draw_language_selector(language);

    ImGui::Spacing();
    if (ImGui::Button(loc::text(language, loc::TextId::Quit), button_size)) {
        action = MainMenuAction::Quit;
    }

    ImGui::End();
    return action;
}

TopBarAction UiRenderer::draw_playing_top_bar(const loc::Language language,
                                              const game::GameSession& session) const {
    TopBarAction action = TopBarAction::None;

    ImGui::SetNextWindowPos(ImVec2(0.0f, 0.0f), ImGuiCond_Always);
    ImGui::SetNextWindowSize(ImVec2(static_cast<float>(GetScreenWidth()), config::TOP_BAR_HEIGHT), ImGuiCond_Always);

    const ImGuiWindowFlags flags =
        ImGuiWindowFlags_NoResize |
        ImGuiWindowFlags_NoMove |
        ImGuiWindowFlags_NoCollapse |
        ImGuiWindowFlags_NoTitleBar |
        ImGuiWindowFlags_NoScrollbar;

    ImGui::Begin("##PlayingTopBar", nullptr, flags);

    if (ImGui::Button(loc::text(language, loc::TextId::BackToMenu))) {
        action = TopBarAction::BackToMenu;
    }

    ImGui::SameLine(0.0f, 24.0f);
    ImGui::Text("%s: %d", loc::text(language, loc::TextId::HudBaseHp), session.base_hp);

    ImGui::SameLine(0.0f, 20.0f);
    ImGui::Text("%s: %d", loc::text(language, loc::TextId::HudGold), session.gold);

    ImGui::SameLine(0.0f, 20.0f);
    ImGui::Text("%s: %d / %d",
                loc::text(language, loc::TextId::HudWave),
                session.current_wave,
                session.total_waves);

    ImGui::SameLine(0.0f, 24.0f);
    ImGui::BeginDisabled(!session.can_start_wave());
    if (ImGui::Button(loc::text(language, loc::TextId::StartWave))) {
        action = TopBarAction::StartWave;
    }
    ImGui::EndDisabled();

    ImGui::SameLine(0.0f, 12.0f);
    const char* speed_label = loc::text(language, loc::TextId::HudSpeed);
    char speed_buf[64];
    std::snprintf(speed_buf, sizeof(speed_buf), "%s: %s###SpeedToggle",
                  speed_label,
                  session.is_fast_forward() ? "2x" : "1x");
    if (ImGui::Button(speed_buf)) {
        action = TopBarAction::ToggleSpeed;
    }

    ImGui::End();
    return action;
}

TilePanelAction UiRenderer::draw_tile_panel(const loc::Language language,
                                            const game::GameSession& session,
                                            const game::GridCoord tile) const {
    if (!session.map.in_bounds(tile.col, tile.row)) {
        return TilePanelAction::Close;
    }

    const game::TileType tile_type = session.map.tile_at(tile.col, tile.row);
    if (tile_type != game::TileType::Buildable && tile_type != game::TileType::Occupied) {
        return TilePanelAction::Close;
    }

    ecs::Entity tower_entity = ecs::INVALID_ENTITY;
    if (tile_type == game::TileType::Occupied) {
        tower_entity = session.tower_at(tile.col, tile.row);
    }
    
    const ecs::Tower* tower = nullptr;
    if (tower_entity != ecs::INVALID_ENTITY) {
        tower = session.registry.towers.try_get(tower_entity);
    }
    
    if (tile_type == game::TileType::Occupied && tower == nullptr) {
        return TilePanelAction::Close;
    }

    const float screen_w = static_cast<float>(GetScreenWidth());
    const float screen_h = static_cast<float>(GetScreenHeight());
    const float panel_w = config::ui::TILE_PANEL_WIDTH;
    const float estimated_h = (tile_type == game::TileType::Buildable) ? 210.0f : 270.0f;

    const game::Vec2 center = session.map.tile_center(tile.col, tile.row);
    float pos_x = center.x + session.map.tile_size * 0.5f + config::ui::TILE_PANEL_OFFSET;
    if (pos_x + panel_w > screen_w - 8.0f) {
        pos_x = center.x - session.map.tile_size * 0.5f - config::ui::TILE_PANEL_OFFSET - panel_w;
    }
    pos_x = std::clamp(pos_x, 8.0f, std::max(8.0f, screen_w - panel_w - 8.0f));

    float pos_y = center.y - estimated_h * 0.5f;
    const float min_y = config::TOP_BAR_HEIGHT + 8.0f;
    const float max_y = std::max(min_y, screen_h - estimated_h - 8.0f);
    pos_y = std::clamp(pos_y, min_y, max_y);

    ImGui::SetNextWindowPos(ImVec2(pos_x, pos_y), ImGuiCond_Always);
    ImGui::SetNextWindowSize(ImVec2(panel_w, 0.0f), ImGuiCond_Always);

    const ImGuiWindowFlags flags =
        ImGuiWindowFlags_AlwaysAutoResize |
        ImGuiWindowFlags_NoResize |
        ImGuiWindowFlags_NoMove |
        ImGuiWindowFlags_NoCollapse |
        ImGuiWindowFlags_NoTitleBar;

    TilePanelAction action = TilePanelAction::None;
    ImGui::Begin("##TilePanel", nullptr, flags);

    if (tile_type == game::TileType::Buildable) {
        ImGui::TextUnformatted(loc::text(language, loc::TextId::BuildTowerTitle));
        ImGui::Separator();
        ImGui::Spacing();

        struct BuildOption {
            ecs::TowerType type;
            TilePanelAction action;
            const char* id;
        };
        constexpr BuildOption options[] = {
            {ecs::TowerType::Basic, TilePanelAction::BuildBasic, "BuildBasic"},
            {ecs::TowerType::Slow,  TilePanelAction::BuildSlow,  "BuildSlow"},
            {ecs::TowerType::Bomb,  TilePanelAction::BuildBomb,  "BuildBomb"}
        };

        for (const BuildOption& opt : options) {
            const config::TowerArchetype& stats = game::tower_archetype(opt.type);
            const bool affordable = session.gold >= stats.cost;
            char label[96];
            std::snprintf(label, sizeof(label), "%s (%d)###%s",
                          loc::text(language, tower_name_id(opt.type)),
                          stats.cost,
                          opt.id);

            ImGui::BeginDisabled(!affordable);
            if (ImGui::Button(label, ImVec2(-1.0f, 0.0f))) {
                action = opt.action;
            }
            ImGui::EndDisabled();
        }
    } else {
        ImGui::TextUnformatted(loc::text(language, tower_name_id(tower->type)));
        ImGui::SameLine();
        ImGui::TextDisabled("(%s %d/%d)",
                            loc::text(language, loc::TextId::TowerLevel),
                            tower->level,
                            config::towers::MAX_LEVEL);
        ImGui::Separator();

        if (tower->damage > 0) {
            ImGui::Text("%s: %d", loc::text(language, loc::TextId::TowerDamage), tower->damage);
        }
        ImGui::Text("%s: %.1f", loc::text(language, loc::TextId::TowerRange), tower->range);
        ImGui::Text("%s: %.2f/s", loc::text(language, loc::TextId::TowerFireRate), tower->fire_rate);

        ImGui::Spacing();

        char target_buf[96];
        std::snprintf(target_buf, sizeof(target_buf), "%s: %s###CycleTarget",
                      loc::text(language, loc::TextId::TowerTargeting),
                      loc::text(language, targeting_name_id(tower->targeting)));
        if (ImGui::Button(target_buf, ImVec2(-1.0f, 0.0f))) {
            action = TilePanelAction::CycleTargeting;
        }

        const bool can_upgrade = game::can_upgrade_tower(*tower);
        const int upgrade_cost = game::tower_upgrade_cost(*tower);
        char upgrade_buf[96];
        if (can_upgrade) {
            std::snprintf(upgrade_buf, sizeof(upgrade_buf), "%s (%d)###UpgradeTower",
                          loc::text(language, loc::TextId::Upgrade),
                          upgrade_cost);
        } else {
            std::snprintf(upgrade_buf, sizeof(upgrade_buf), "%s (%s)###UpgradeTower",
                          loc::text(language, loc::TextId::Upgrade),
                          loc::text(language, loc::TextId::TowerMaxLevel));
        }
        ImGui::BeginDisabled(!can_upgrade || session.gold < upgrade_cost);
        if (ImGui::Button(upgrade_buf, ImVec2(-1.0f, 0.0f))) {
            action = TilePanelAction::Upgrade;
        }
        ImGui::EndDisabled();

        const int refund = game::tower_sell_refund(*tower);
        char sell_buf[96];
        std::snprintf(sell_buf, sizeof(sell_buf), "%s (+%d)###SellTower",
                      loc::text(language, loc::TextId::Sell),
                      refund);
        if (ImGui::Button(sell_buf, ImVec2(-1.0f, 0.0f))) {
            action = TilePanelAction::Sell;
        }
    }

    ImGui::Spacing();
    if (ImGui::Button(loc::text(language, loc::TextId::Close), ImVec2(-1.0f, 0.0f))) {
        action = TilePanelAction::Close;
    }

    ImGui::End();
    return action;
}

DebugOverlayAction UiRenderer::draw_debug_overlay(const loc::Language language,
                                                  const game::GameSession& session,
                                                  DebugOverlayState& state,
                                                  bool& is_open) const {
    DebugOverlayAction action;

    ImGui::SetNextWindowPos(ImVec2(16.0f, config::TOP_BAR_HEIGHT + 12.0f), ImGuiCond_FirstUseEver);
    ImGui::SetNextWindowSize(ImVec2(320.0f, 0.0f), ImGuiCond_FirstUseEver);

    char title_buf[96];
    std::snprintf(title_buf, sizeof(title_buf), "%s###DebugOverlay",
                  loc::text(language, loc::TextId::DebugOverlayTitle));

    if (!ImGui::Begin(title_buf, &is_open, ImGuiWindowFlags_AlwaysAutoResize)) {
        ImGui::End();
        return action;
    }

    // Enemy Spawner
    ImGui::TextUnformatted(loc::text(language, loc::TextId::DebugEnemySpawner));
    ImGui::Separator();

    constexpr ecs::EnemyType enemy_types[] = {
        ecs::EnemyType::Basic,
        ecs::EnemyType::Fast,
        ecs::EnemyType::Heavy
    };

    char type_label[96];
    std::snprintf(type_label, sizeof(type_label), "%s###DebugEnemyType",
                  loc::text(language, loc::TextId::DebugEnemyType));
    if (ImGui::BeginCombo(type_label, loc::text(language, enemy_name_id(state.enemy_type)))) {
        for (const ecs::EnemyType candidate : enemy_types) {
            const bool selected = (candidate == state.enemy_type);
            if (ImGui::Selectable(loc::text(language, enemy_name_id(candidate)), selected)) {
                state.enemy_type = candidate;
            }
            if (selected) {
                ImGui::SetItemDefaultFocus();
            }
        }
        ImGui::EndCombo();
    }

    draw_clamped_int_input(loc::text(language, loc::TextId::DebugCount), "DebugSpawnCount", state.spawn_count);

    if (draw_full_width_button(loc::text(language, loc::TextId::DebugSpawn), "DebugSpawnBtn")) {
        action.type = DebugOverlayActionType::SpawnEnemies;
        action.enemy_type = state.enemy_type;
        action.amount = state.spawn_count;
    }

    ImGui::Spacing();

    // Economy & Player HP
    ImGui::TextUnformatted(loc::text(language, loc::TextId::DebugEconomyAndHp));
    ImGui::Separator();

    draw_clamped_int_input(loc::text(language, loc::TextId::DebugGoldAmount), "DebugGoldInput", state.gold_amount);
    if (draw_full_width_button(loc::text(language, loc::TextId::DebugAddGold), "DebugAddGoldBtn")) {
        action.type = DebugOverlayActionType::AddGold;
        action.amount = state.gold_amount;
    }

    ImGui::Spacing();

    draw_clamped_int_input(loc::text(language, loc::TextId::DebugHpAmount), "DebugHpInput", state.hp_amount);
    if (draw_full_width_button(loc::text(language, loc::TextId::DebugAddHp), "DebugAddHpBtn")) {
        action.type = DebugOverlayActionType::AddHp;
        action.amount = state.hp_amount;
    }

    ImGui::Spacing();

    // Wave & Board Controls
    ImGui::TextUnformatted(loc::text(language, loc::TextId::DebugWaveControls));
    ImGui::Separator();

    const bool can_trigger_wave = !session.is_game_over() && session.current_wave < session.total_waves;
    ImGui::BeginDisabled(!can_trigger_wave);
    if (draw_full_width_button(loc::text(language, loc::TextId::DebugNextWave), "DebugNextWaveBtn")) {
        action.type = DebugOverlayActionType::TriggerNextWave;
    }
    ImGui::EndDisabled();

    const bool has_enemies = !session.registry.enemies.empty() || !session.debug_spawn_queue.empty();
    ImGui::BeginDisabled(!has_enemies);
    if (draw_full_width_button(loc::text(language, loc::TextId::DebugClearEnemies), "DebugClearEnemiesBtn")) {
        action.type = DebugOverlayActionType::ClearAllEnemies;
    }
    ImGui::EndDisabled();

    ImGui::End();
    return action;
}

ModalAction UiRenderer::draw_modal_screen(const loc::Language language,
                                          const loc::TextId title_id,
                                          const loc::TextId body_id,
                                          const bool show_restart) const {
    ModalAction action = ModalAction::None;

    begin_centered_window("##Screen", config::ui::MODAL_WIDTH, config::ui::MODAL_HEIGHT);

    ImGui::TextUnformatted(loc::text(language, title_id));
    ImGui::Separator();
    ImGui::Spacing();
    ImGui::TextWrapped("%s", loc::text(language, body_id));
    ImGui::Spacing();
    ImGui::Spacing();

    const ImVec2 button_size(-1.0f, config::ui::MODAL_BUTTON_HEIGHT);
    if (show_restart) {
        if (ImGui::Button(loc::text(language, loc::TextId::Restart), button_size)) {
            action = ModalAction::Restart;
        }
        ImGui::Spacing();
    }

    if (ImGui::Button(loc::text(language, loc::TextId::BackToMenu), button_size)) {
        action = ModalAction::BackToMenu;
    }

    ImGui::End();
    return action;
}

}
