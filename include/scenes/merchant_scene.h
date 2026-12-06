#pragma once

#include <memory>
#include <random>
#include <vector>

#include "cards/card.h"
#include "player.h"
#include "scenes/scene.h"
#include "ui/base_elements.h"

class MerchantScene: public Scene {
private:
    struct CardOffer {
        std::unique_ptr<Card> card;
        uint32_t price = 0;
        bool is_sold = false;
    };

    std::mt19937 m_random_gen;

    std::vector<CardOffer> m_card_offers;
    int32_t m_hovered_offer = -1;

    ui::Button* m_mana_button = nullptr;
    bool m_is_mana_sold = false;

    ui::Button* m_proceed_button = nullptr;

public:
    Player* m_player = nullptr;
    std::vector<std::unique_ptr<Card>>* m_deck = nullptr;

private:
    void stock_cards();
    void create_buttons();

    void buy_card(CardOffer& offer);
    void buy_max_mana();

    bool can_afford(uint32_t price) const;

public:
    MerchantScene();

    void initialize() override;
    void update(float delta_time) override;
    void render() const override;
    void render_ui() const override;
    void shutdown() override;
};
