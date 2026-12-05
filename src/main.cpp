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
    bool should_quit = false;
};

void load_ui_font() {
    constexpr const char* BASE_FONT_PATH = "assets/fonts/base.ttf";
    constexpr const char* CJK_FONT_PATH = "assets/fonts/cjk.ttf";
    constexpr float font_size = 20.0f;

    ImGuiIO& io = ImGui::GetIO();
    ImFont* base_font = nullptr;

    if (FileExists(BASE_FONT_PATH)) {
        base_font = io.Fonts->AddFontFromFileTTF(BASE_FONT_PATH, font_size);
        if (base_font != nullptr) {
            io.FontDefault = base_font;
            TraceLog(LOG_INFO, "Loaded base UI font: %s", BASE_FONT_PATH);
        }
    } else {
        TraceLog(LOG_WARNING, "Base UI font not found: %s", BASE_FONT_PATH);
    }

    if (FileExists(CJK_FONT_PATH)) {
        ImFontConfig cfg;
        cfg.MergeMode = (base_font != nullptr);
        ImFont* cjk_font = io.Fonts->AddFontFromFileTTF(CJK_FONT_PATH, font_size, &cfg);
        if (cjk_font != nullptr) {
            if (base_font == nullptr) {
                io.FontDefault = cjk_font;
            }
            TraceLog(LOG_INFO, "Loaded CJK UI font (merged=%d): %s", cfg.MergeMode ? 1 : 0, CJK_FONT_PATH);
        }
    } else {
        TraceLog(LOG_WARNING, "CJK UI font not found: %s; Kanji glyphs will not render.", CJK_FONT_PATH);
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
    begin_centered_window("##MainMenu", 360.0f, 320.0f);

    const char* title = loc::text(app.language, loc::TextId::GameTitle);
    const float title_width = ImGui::CalcTextSize(title).x;
    ImGui::SetCursorPosX((ImGui::GetWindowWidth() - title_width) * 0.5f);
    ImGui::TextUnformatted(title);

    ImGui::Spacing();
    ImGui::Separator();
    ImGui::Spacing();

    const ImVec2 button_size(-1.0f, 40.0f);
    if (ImGui::Button(loc::text(app.language, loc::TextId::Play), button_size)) {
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

void draw_placeholder_screen(App& app, const loc::TextId title_id, const loc::TextId body_id, const bool show_restart) {
    begin_centered_window("##Screen", 420.0f, 220.0f);

    ImGui::TextUnformatted(loc::text(app.language, title_id));
    ImGui::Separator();
    ImGui::Spacing();
    ImGui::TextWrapped("%s", loc::text(app.language, body_id));
    ImGui::Spacing();
    ImGui::Spacing();

    const ImVec2 button_size(-1.0f, 38.0f);
    if (show_restart) {
        if (ImGui::Button(loc::text(app.language, loc::TextId::Restart), button_size)) {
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
    InitWindow(1280, 720, "Tower Defense");
    SetExitKey(KEY_NULL);
    SetTargetFPS(60);

    rlImGuiBeginInitImGui();
    ImGui::StyleColorsDark();
    load_ui_font();
    rlImGuiEndInitImGui();

    App app;

    while (!WindowShouldClose() && !app.should_quit) {
        BeginDrawing();
        ClearBackground(Color{24, 28, 36, 255});

        rlImGuiBegin();
        switch (app.state) {
            case AppState::MainMenu:
                draw_main_menu(app);
                break;
            case AppState::Playing:
                draw_placeholder_screen(app, loc::TextId::PlayingTitle, loc::TextId::PlayingPlaceholder, false);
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
