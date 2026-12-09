#pragma once

#include <cstddef>

namespace loc {

    enum class Language : size_t {
        English = 0,
        Romanian,
        Japanese,
        Count
    };

    enum class TextId : size_t {
        GameTitle = 0,
        Play,
        Benchmark,
        Quit,
        LanguageLabel,
        BackToMenu,
        BenchmarkTitle,
        BenchmarkPlaceholder,
        VictoryTitle,
        VictoryPlaceholder,
        GameOverTitle,
        GameOverPlaceholder,
        Restart,
        HudBaseHp,
        HudGold,
        HudWave,
        StartWave,
        HudSpeed,
        BuildTowerTitle,
        TowerBasic,
        TowerSlow,
        TowerBomb,
        TowerLevel,
        TowerMaxLevel,
        TowerDamage,
        TowerRange,
        TowerFireRate,
        TowerTargeting,
        TargetFirst,
        TargetClosest,
        TargetStrongest,
        Upgrade,
        Sell,
        Close,
        Count
    };

    inline constexpr size_t LANGUAGE_COUNT = static_cast<size_t>(Language::Count);
    inline constexpr size_t TEXT_COUNT = static_cast<size_t>(TextId::Count);

    inline constexpr const char* LANGUAGE_NAMES[LANGUAGE_COUNT] = {
        "English",
        "Română",
        "日本語"
    };

    inline constexpr const char* TEXT_TABLE[LANGUAGE_COUNT][TEXT_COUNT] = {
        // English
        {
            "Tower Defense",
            "Play",
            "Benchmark",
            "Quit",
            "Language",
            "Back to Menu",
            "Performance Benchmark",
            "Stress-test benchmark scene coming soon.",
            "Victory!",
            "You defended the base.",
            "Game Over",
            "The base has fallen.",
            "Restart",
            "HP",
            "Gold",
            "Wave",
            "Start Wave",
            "Speed",
            "Build Tower",
            "Basic Tower",
            "Slow Tower",
            "Bomb Tower",
            "Level",
            "MAX",
            "Damage",
            "Range",
            "Rate",
            "Target",
            "First",
            "Closest",
            "Strongest",
            "Upgrade",
            "Sell",
            "Close"
        },
        // Romanian
        {
            "Tower Defense",
            "Joacă",
            "Benchmark",
            "Ieșire",
            "Limbă",
            "Înapoi la Meniu",
            "Test de Performanță",
            "Scena de benchmark urmează în curând.",
            "Victorie!",
            "Ai apărat baza cu succes.",
            "Joc Terminat",
            "Baza a fost distrusă.",
            "Reîncepe",
            "Viață",
            "Aur",
            "Val",
            "Începe Valul",
            "Viteză",
            "Construiește Turn",
            "Turn de Bază",
            "Turn de Încetinire",
            "Turn cu Bombe",
            "Nivel",
            "MAX",
            "Daune",
            "Rază",
            "Rată",
            "Țintă",
            "Primul",
            "Apropiat",
            "Puternic",
            "Îmbunătățește",
            "Vinde",
            "Închide"
        },
        // Japanese (with Kanji)
        {
            "タワー防衛戦",
            "出撃",
            "性能測定",
            "終了",
            "言語選択",
            "主画面へ戻る",
            "性能測定画面",
            "負荷試験場面は準備中です。",
            "勝利！",
            "拠点を守り抜きました。",
            "敗北",
            "拠点が陥落しました。",
            "再挑戦",
            "耐久",
            "資金",
            "波",
            "波開始",
            "速度",
            "塔を建設",
            "基本塔",
            "減速塔",
            "爆弾塔",
            "段階",
            "最大",
            "攻撃力",
            "射程",
            "攻撃速度",
            "標的",
            "先頭",
            "最近",
            "最強",
            "強化",
            "売却",
            "閉じる"
        }
    };

    constexpr const char* language_name(const Language lang) noexcept {
        const size_t idx = static_cast<size_t>(lang);
        if (idx >= LANGUAGE_COUNT) return "";
        return LANGUAGE_NAMES[idx];
    }

    constexpr const char* text(const Language lang, const TextId id) noexcept {
        const size_t lang_idx = static_cast<size_t>(lang);
        const size_t text_idx = static_cast<size_t>(id);
        if (lang_idx >= LANGUAGE_COUNT || text_idx >= TEXT_COUNT) return "";
        return TEXT_TABLE[lang_idx][text_idx];
    }

}
