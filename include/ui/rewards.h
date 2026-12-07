#pragma once

#include <cstdint>
#include <memory>
#include <string>
#include <vector>

#include "cards/card.h"
#include "player.h"
#include "ui/card_choice.h"

namespace ui {

struct RewardsConfig {
    uint32_t gold = 0;

    uint32_t card_reward_count = 1;
    uint32_t card_choice_count = 3;

    uint32_t relic_count = 0;
    Player* player = nullptr;
    std::vector<std::unique_ptr<Card>>* deck = nullptr;
};

class RewardsScreen {
private:
    enum class RewardType { Gold, Card, Relic };

    struct Reward {
        RewardType type;
        std::string label;
        std::string relic_id; // Relic only
        std::string relic_description; // Relic only
        bool is_claimed = false;
    };

    bool m_is_open = false;
    std::vector<Reward> m_rewards;

    uint32_t m_gold = 0;
    uint32_t m_card_choice_count = 0;
    Player* m_player = nullptr;
    std::vector<std::unique_ptr<Card>>* m_deck = nullptr;

    CardChoice m_card_choice;
    Reward* m_choosing_for = nullptr; // The card reward whose CardChoice is open

private:
    void claim(Reward& reward);

public:
    void open(const RewardsConfig& config);
    void close();

    bool is_open() const {
        return m_is_open;
    }

    bool run();
};

} // namespace ui
