#include "render/UiRenderer.hpp"

#include <cstddef>
#include <cstdio>

#include "Config.hpp"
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
