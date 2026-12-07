#include "ui/rewards.h"

#include "audio.h"
#include "constants.h"
#include "relic.h"
#include "ui/ui.h"
#include "ui/widgets.h"

namespace ui {

void RewardsScreen::open(const RewardsConfig& config) {
    m_is_open = true;
    m_rewards.clear();
    m_card_choice.close();
    m_choosing_for = nullptr;

    m_gold = config.gold;
    m_card_choice_count = config.card_choice_count;
    m_player = config.player;
    m_deck = config.deck;

    if (m_gold > 0) {
        Reward reward;
        reward.type = RewardType::Gold;
        reward.label = TextFormat("%i Gold", m_gold);
        m_rewards.push_back(reward);
    }

    if (m_card_choice_count > 0) {
        for (uint32_t i = 0; i < config.card_reward_count; ++i) {
            Reward reward;
            reward.type = RewardType::Card;
            reward.label = "Add a card to your deck";
            m_rewards.push_back(reward);
        }
    }

    if (config.relic_count > 0 && m_player != nullptr) {
        std::vector<std::string> owned;
        for (const auto& relic : m_player->m_relics) {
            owned.push_back(relic->m_id);
        }

        for (const std::string& id : Relic::get_random_relics(config.relic_count, owned)) {
            std::unique_ptr<Relic> preview(Relic::create(id));
            if (!preview) {
                continue;
            }

            Reward reward;
            reward.type = RewardType::Relic;
            reward.label = "Relic: " + preview->m_display_name;
            reward.relic_id = id;
            reward.relic_description = preview->m_description;
            m_rewards.push_back(reward);
        }
    }
}

void RewardsScreen::close() {
    m_is_open = false;
    m_rewards.clear();
    m_card_choice.close();
    m_choosing_for = nullptr;
}

void RewardsScreen::claim(Reward& reward) {
    switch (reward.type) {
        case (RewardType::Gold): {
            Audio::get().play_sound("gain_gold");
            m_player->m_gold += m_gold;
            reward.is_claimed = true;
            break;
        }

        case (RewardType::Card): {
            // Claimed only once a card is picked; skipping leaves the reward there
            m_card_choice.open(Card::pick_random_card_ids(m_card_choice_count));
            m_choosing_for = &reward;
            break;
        }

        case (RewardType::Relic): {
            m_player->add_relic(Relic::create(reward.relic_id));
            reward.is_claimed = true;
            break;
        }
    }
}

bool RewardsScreen::run() {
    if (!m_is_open) {
        return false;
    }

    ui::dim_screen();

    static constexpr float PADDING = 28.0f;
    static constexpr float SPACING = 14.0f;
    static constexpr float TITLE_HEIGHT = 64.0f;
    static constexpr Vector2 REWARD_SIZE = {500.0f, 75.0f};
    static constexpr Vector2 PROCEED_SIZE = {460.0f, 64.0f};

    // Nothing behind the card choice reacts while it's open
    const bool was_blocked = ui::is_input_blocked();
    ui::set_input_blocked(was_blocked || m_card_choice.is_open());

    // Panel sized to the title, the unclaimed rewards and Proceed
    size_t unclaimed = 0;
    for (const Reward& reward : m_rewards) {
        unclaimed += reward.is_claimed ? 0 : 1;
    }

    const float width = REWARD_SIZE.x + PADDING * 2.0f;
    const float height = PADDING * 2.0f + TITLE_HEIGHT + PROCEED_SIZE.y
        + static_cast<float>(unclaimed) * (REWARD_SIZE.y + SPACING) + SPACING;
    const Rectangle bounds = {
        constants::SCREEN_CENTER.x - width * 0.5f,
        constants::SCREEN_CENTER.y - height * 0.5f,
        width,
        height
    };

    ui::panel(bounds);

    float y = bounds.y + PADDING;

    ui::text_outlined(
        "main",
        "Victory!",
        {constants::SCREEN_CENTER.x, y + TITLE_HEIGHT * 0.5f},
        64,
        WHITE,
        2.0f,
        BLACK
    );
    y += TITLE_HEIGHT + SPACING;

    Reward* clicked = nullptr;

    for (Reward& reward : m_rewards) {
        if (reward.is_claimed) {
            continue;
        }

        const Vector2 center = {constants::SCREEN_CENTER.x, y + REWARD_SIZE.y * 0.5f};
        if (ui::button(reward.label, center, REWARD_SIZE)) {
            clicked = &reward;
        }

        const Rectangle reward_bounds =
            {center.x - REWARD_SIZE.x * 0.5f, y, REWARD_SIZE.x, REWARD_SIZE.y};
        if (reward.type == RewardType::Relic && ui::is_hovered(reward_bounds)) {
            ui::tooltip(
                Tooltip(reward.label, reward.relic_description)
                    .set_placement(TooltipPlacement::RightTop),
                reward_bounds
            );
        }

        y += REWARD_SIZE.y + SPACING;
    }

    const bool proceed = ui::button(
        "Proceed",
        {constants::SCREEN_CENTER.x, y + PROCEED_SIZE.y * 0.5f},
        PROCEED_SIZE
    );

    ui::set_input_blocked(was_blocked);

    // Popup on top of the panel
    if (m_card_choice.is_open()) {
        const std::string card_id = m_card_choice.run();

        if (!card_id.empty() && m_deck != nullptr && m_choosing_for != nullptr) {
            m_deck->push_back(std::unique_ptr<Card>(new Card(card_id)));
            m_choosing_for->is_claimed = true;
        }

        if (!m_card_choice.is_open()) {
            m_choosing_for = nullptr;
        }
    }

    if (clicked != nullptr) {
        this->claim(*clicked);
    }

    if (proceed) {
        this->close();
        return true;
    }

    return false;
}

} // namespace ui
