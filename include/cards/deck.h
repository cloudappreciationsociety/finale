#pragma once

#include <random>

#include "cards/card.h"

class Deck {
private:
    std::mt19937 m_random_gen;
    uint32_t m_cards_to_draw = 0;
    float m_draw_timer = 0.0f;

public:
    std::vector<Card*> m_hand;
    std::vector<Card*> m_draw_pile;
    std::vector<Card*> m_discard_pile;
    Card* m_hovering_card = nullptr;

private:
    void shuffle_cards(std::vector<Card*>& cards);

public:
    Deck();

    void reset();
    void set_cards(const std::vector<std::unique_ptr<Card>>& cards);

    void draw_cards();
    void queue_draw(uint32_t count);
    bool draw_card();
    void discard_hand();

    void layout_hand();

    void update(float delta_time);

    void render_hand() const;
    void render_ui() const;
};