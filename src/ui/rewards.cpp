#include "ui/rewards.h"

#include <algorithm>
#include <memory>
#include <random>
#include <vector>

#include "cards/card.h"
#include "constants.h"
#include "ui/base_elements.h"
#include "ui/card_choice.h"
#include "ui/tooltip.h"
#include "ui/ui_manager.h"

namespace ui {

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
                    new CardChoice(ids, [card_button, on_card](const std::string& card_id) {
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