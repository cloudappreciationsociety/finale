#include "ui/rewards.h"

#include <algorithm>
#include <memory>
#include <random>
#include <vector>

#include "cards/card.h"
#include "constants.h"
#include "ui/base_elements.h"
#include "ui/tooltip.h"
#include "ui/ui_manager.h"

namespace ui {

// Dims everything, shows a few cards and lets the player click one
class CardChoicePopup: public Element {
private:
    std::vector<std::string> m_card_ids;
    std::function<void(const std::string&)> m_on_card_chosen;
    std::vector<std::unique_ptr<Card>> m_cards;
    TextLabel m_title;
    Button m_skip;

public:
    CardChoicePopup(
        const std::vector<std::string>& card_ids,
        const std::function<void(const std::string&)>& on_card_chosen
    ) :
        m_card_ids(card_ids),
        m_on_card_chosen(on_card_chosen),
        m_title("Choose a card", 56),
        m_skip("Skip", {250.0f, 100.0f}) {
        for (const std::string& id : card_ids) {
            m_cards.push_back(std::unique_ptr<Card>(new Card(id)));
        }

        const float scale = (constants::SCREEN_SIZE.y * 0.45f) / CardModel::BASE_HEIGHT;
        const float card_width = CardModel::BASE_WIDTH * scale;
        const float gap = card_width * 0.25f;

        const float count = static_cast<float>(m_cards.size());
        const float total_width = count * card_width + (count - 1.0f) * gap;
        float cursor_x = constants::SCREEN_CENTER.x - total_width / 2.0f + card_width / 2.0f;

        for (auto& card : m_cards) {
            card->set_pose({cursor_x, constants::SCREEN_CENTER.y}, 0.0f, scale);
            cursor_x += card_width + gap;
        }

        m_title.set_center({constants::SCREEN_CENTER.x, constants::SCREEN_SIZE.y * 0.15f});
        m_skip.set_center({constants::SCREEN_CENTER.x, constants::SCREEN_SIZE.y * 0.85f});
        m_skip.m_on_click = [this]() { this->mark_for_deletion(); };
    }

    bool update(float delta_time, const Input& input) override {
        // Which card is under the mouse?
        int32_t hovered_index = -1;
        if (!input.is_blocked) {
            for (int32_t i = static_cast<int32_t>(m_cards.size()) - 1; i >= 0; --i) {
                if (m_cards[i]->m_model.contains_point(input.mouse_position)) {
                    hovered_index = i;
                    break;
                }
            }
        }

        for (size_t i = 0; i < m_cards.size(); ++i) {
            m_cards[i]->m_is_hovered = (static_cast<int32_t>(i) == hovered_index);
            m_cards[i]->update(delta_time);
        }

        m_skip.update(delta_time, input);
        if (this->is_marked_for_deletion()) {
            return true;
        }

        if (hovered_index >= 0 && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
            const std::string chosen = m_card_ids[hovered_index];
            this->mark_for_deletion();

            if (m_on_card_chosen) {
                m_on_card_chosen(chosen);
            }
        }

        // Nothing underneath may react while this is up
        return true;
    }

    void render() const override {
        DrawRectangle(
            0,
            0,
            static_cast<int32_t>(constants::SCREEN_SIZE.x),
            static_cast<int32_t>(constants::SCREEN_SIZE.y),
            Fade(BLACK, 0.75f)
        );

        m_title.render();

        // Draw hovered card last so it's on top of the others
        for (const auto& card : m_cards) {
            if (!card->m_is_hovered) {
                card->render();
            }
        }

        for (const auto& card : m_cards) {
            if (card->m_is_hovered) {
                card->render();
            }
        }

        m_skip.render();
    }
};

void open_rewards_screen(const RewardsConfig& config) {
    Grid* list = Manager::get().add(LayerId::Screen, new Grid(GridLayout::Vertical));

    list->set_center(constants::SCREEN_CENTER);
    list->add(new TextLabel("Victory!", 64));

    // Gold
    if (config.gold > 0) {
        Button* gold_button =
            list->add(new Button(TextFormat("%i Gold", config.gold), {500.0f, 75.0f}));

        const int32_t gold = config.gold;
        const auto on_gold = config.on_gold;

        gold_button->m_on_click = [gold_button, gold, on_gold]() {
            if (on_gold) {
                on_gold(gold);
            }
            gold_button->mark_for_deletion();
        };
    }

    // Add a card to the deck
    if (config.card_choice_count > 0 && config.card_reward_count > 0) {
        for (size_t i = 0; i < config.card_reward_count; ++i) {
            Button* card_button = list->add(new Button("Add a card to your deck", {500.0f, 75.0f}));

            const int32_t choice_count = config.card_choice_count;
            const auto on_card = config.on_card_chosen;

            card_button->m_on_click = [card_button, choice_count, on_card]() {
                const auto ids = Card::pick_random_card_ids(choice_count);

                // Claimed only when a card is picked; skipping leaves the button there
                Manager::get().add(
                    LayerId::Popup,
                    new CardChoicePopup(ids, [card_button, on_card](const std::string& card_id) {
                        if (on_card) {
                            on_card(card_id);
                        }
                        card_button->mark_for_deletion();
                    })
                );
            };
        }
    }

    // Relics
    if (config.relic_count > 0 && config.player != nullptr) {
        std::vector<std::string> owned_relics;
        for (const auto& relic : config.player->m_relics) {
            owned_relics.push_back(relic->m_id);
        }

        const std::vector<std::string> reward_ids =
            Relic::get_random_relics(config.relic_count, owned_relics);

        for (const std::string& relic_id : reward_ids) {
            std::unique_ptr<Relic> preview(Relic::create(relic_id));

            Button* relic_button = list->add(new Button(
                TextFormat("Relic: %s", preview->m_display_name.c_str()),
                {500.0f, 75.0f}
            ));

            const auto on_relic = config.on_relic;

            relic_button->m_on_click = [relic_button, relic_id, on_relic]() {
                if (on_relic) {
                    on_relic(relic_id);
                }
                relic_button->mark_for_deletion();
            };
        }
    }

    // Leave
    Button* proceed_button = list->add(new Button("Proceed", {460.0f, 64.0f}));
    const auto on_proceed = config.on_proceed;
    proceed_button->m_on_click = [list, on_proceed]() {
        list->mark_for_deletion();
        if (on_proceed) {
            on_proceed();
        }
    };
}

} // namespace ui