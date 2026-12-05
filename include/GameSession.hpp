#pragma once

#include "Config.hpp"
#include "Map.hpp"
#include "Registry.hpp"

namespace game {

    struct GameSession {
        static constexpr int STARTING_BASE_HP = config::STARTING_BASE_HP;
        static constexpr int STARTING_GOLD = config::STARTING_GOLD;
        static constexpr int DEFAULT_TOTAL_WAVES = config::DEFAULT_TOTAL_WAVES;

        ecs::Registry registry;
        Map map;

        int base_hp = STARTING_BASE_HP;
        int gold = STARTING_GOLD;
        int current_wave = 0;
        int total_waves = DEFAULT_TOTAL_WAVES;
        bool wave_active = false;
        bool fast_forward = false;

        GameSession() {
            reset();
        }

        void reset() {
            registry.clear();
            map = Map::create_default();
            base_hp = STARTING_BASE_HP;
            gold = STARTING_GOLD;
            current_wave = 0;
            total_waves = DEFAULT_TOTAL_WAVES;
            wave_active = false;
            fast_forward = false;
        }

        void damage_base(const int amount) noexcept {
            if (amount <= 0) return;
            base_hp -= amount;
            if (base_hp < 0) {
                base_hp = 0;
            }
        }

        void add_gold(const int amount) noexcept {
            if (amount <= 0) return;
            gold += amount;
        }

        bool spend_gold(const int amount) noexcept {
            if (amount < 0 || gold < amount) return false;
            gold -= amount;
            return true;
        }

        void toggle_fast_forward() noexcept {
            fast_forward = !fast_forward;
        }

        bool is_fast_forward() const noexcept {
            return fast_forward;
        }

        float speed_multiplier() const noexcept {
            return fast_forward ? config::FAST_FORWARD_SPEED : config::NORMAL_SPEED;
        }

        bool is_game_over() const noexcept {
            return base_hp <= 0;
        }

        bool is_victory() const noexcept {
            return !is_game_over() && current_wave >= total_waves && !wave_active && registry.alive_count == 0;
        }
    };

}
