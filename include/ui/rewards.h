#pragma once

#include <cstdint>
#include <functional>
#include <string>

class Player;

namespace ui {

struct RewardsConfig {
    uint32_t gold = 0;

    uint32_t card_reward_count = 1;
    uint32_t card_choice_count = 3;

    uint32_t relic_count = 0;
    Player* player = nullptr;

    std::function<void(uint32_t gold)> on_gold;
    std::function<void(const std::string& card_id)> on_card_chosen;
    std::function<void(const std::string& relic_id)> on_relic;
    std::function<void()> on_proceed;
};

void open_rewards_screen(const RewardsConfig& config);

} // namespace ui
