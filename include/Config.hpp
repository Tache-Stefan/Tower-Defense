#pragma once

#include <cstdint>

namespace config {

    struct RGBA {
        uint8_t r = 0;
        uint8_t g = 0;
        uint8_t b = 0;
        uint8_t a = 255;
    };

    // Window
    inline constexpr const char* WINDOW_TITLE = "Tower Defense";
    inline constexpr int WINDOW_WIDTH = 1280;
    inline constexpr int WINDOW_HEIGHT = 720;
    inline constexpr int TARGET_FPS = 60;

    // UI & Fonts
    inline constexpr const char* BASE_FONT_PATH = "assets/fonts/base.ttf";
    inline constexpr const char* CJK_FONT_PATH = "assets/fonts/cjk.ttf";
    inline constexpr float UI_FONT_SIZE = 20.0f;
    inline constexpr float TOP_BAR_HEIGHT = 56.0f;
    inline constexpr float MAP_VIEWPORT_PADDING = 16.0f;

    namespace ui {
        inline constexpr float MAIN_MENU_WIDTH = 360.0f;
        inline constexpr float MAIN_MENU_HEIGHT = 320.0f;
        inline constexpr float MODAL_WIDTH = 420.0f;
        inline constexpr float MODAL_HEIGHT = 220.0f;
        inline constexpr float MENU_BUTTON_HEIGHT = 40.0f;
        inline constexpr float MODAL_BUTTON_HEIGHT = 38.0f;
    }

    // Map
    inline constexpr int MAP_COLS = 16;
    inline constexpr int MAP_ROWS = 9;
    inline constexpr float MAP_DEFAULT_TILE_SIZE = 64.0f;
    inline constexpr float MAP_MIN_TILE_SIZE = 8.0f;

    // Gameplay / Session
    inline constexpr int STARTING_BASE_HP = 20;
    inline constexpr int STARTING_GOLD = 150;
    inline constexpr int DEFAULT_TOTAL_WAVES = 5;
    inline constexpr float NORMAL_SPEED = 1.0f;
    inline constexpr float FAST_FORWARD_SPEED = 2.0f;
    inline constexpr float FIXED_DT = 1.0f / 60.0f;
    inline constexpr float MAX_FRAME_DT = 0.25f;

    // Color Palette
    namespace colors {
        inline constexpr RGBA BACKGROUND          = {24, 28, 36, 255};
        inline constexpr RGBA TILE_PATH           = {168, 138, 96, 255};
        inline constexpr RGBA TILE_BUILDABLE      = {74, 126, 78, 255};
        inline constexpr RGBA TILE_BUILDABLE_ALT  = {66, 118, 70, 255};
        inline constexpr RGBA TILE_OCCUPIED       = {72, 92, 114, 255};
        inline constexpr RGBA TILE_BLOCKED        = {52, 58, 68, 255};
        inline constexpr RGBA TILE_BLOCKED_INSET  = {38, 42, 50, 255};
        inline constexpr RGBA GRID_LINE           = {20, 24, 30, 90};
        inline constexpr RGBA PATH_CENTERLINE     = {215, 192, 148, 160};
        inline constexpr RGBA SPAWN_FILL          = {210, 72, 64, 255};
        inline constexpr RGBA SPAWN_OUTLINE       = {255, 220, 210, 255};
        inline constexpr RGBA BASE_FILL           = {66, 152, 232, 255};
        inline constexpr RGBA BASE_OUTLINE        = {215, 240, 255, 255};
        inline constexpr RGBA HOVER_VALID_FILL    = {255, 255, 255, 40};
        inline constexpr RGBA HOVER_VALID_BORDER  = {240, 255, 240, 220};
        inline constexpr RGBA HOVER_INVALID_FILL  = {255, 90, 90, 35};
        inline constexpr RGBA HOVER_INVALID_BORDER = {255, 110, 110, 200};
        inline constexpr RGBA ENEMY_BASIC         = {224, 92, 78, 255};
        inline constexpr RGBA ENEMY_FAST          = {242, 196, 68, 255};
        inline constexpr RGBA ENEMY_HEAVY         = {156, 86, 204, 255};
        inline constexpr RGBA ENEMY_OUTLINE       = {20, 24, 30, 255};
        inline constexpr RGBA HP_BAR_BG           = {30, 34, 42, 220};
        inline constexpr RGBA HP_BAR_FILL         = {92, 214, 112, 255};
    }

    struct EnemyArchetype {
        int max_hp;
        float speed;
        int gold_reward;
        int base_damage;
        float radius;
        RGBA color;
    };

    namespace enemies {
        inline constexpr EnemyArchetype BASIC = {50,  1.8f, 15, 1, 0.26f, colors::ENEMY_BASIC};
        inline constexpr EnemyArchetype FAST  = {30,  3.2f, 12, 1, 0.20f, colors::ENEMY_FAST};
        inline constexpr EnemyArchetype HEAVY = {150, 1.0f, 35, 3, 0.34f, colors::ENEMY_HEAVY};
    }

}
