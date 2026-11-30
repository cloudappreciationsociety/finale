#pragma once

#include <random>

#include "cards/card.h"
#include "ui/icon.h"

class Deck {
private:
    std::mt19937 m_random_gen;
    uint32_t m_cards_to_draw = 0;
    float m_draw_timer = 0.0f;
    bool m_can_play_cards = false; // If it's not our turn, disallow card selection and playing

    ui::Icon m_draw_pile_icon;
    ui::Icon m_discard_pile_icon;

public:
    std::vector<Card*> m_hand;
    std::vector<Card*> m_draw_pile;
    std::vector<Card*> m_discard_pile;
    Card* m_hovering_card = nullptr;

    Card* m_selected_card = nullptr; // The card we've clicked on and are looking to play

    // Offset from mouse position to card center on select; maintained during movement
    Vector2 m_select_offset = {0.0f, 0.0f};

    Enemy* m_aim_target = nullptr;

private:
    void shuffle_cards(std::vector<Card*>& cards);

public:
    Deck();

    bool is_aiming() const;
    void reset();
    void set_cards(const std::vector<std::unique_ptr<Card>>& cards);

    void draw_cards(uint32_t count);
    void draw_cards();
    void queue_draw(uint32_t count);
    bool draw_card();
    void discard_hand();

    void layout_hand();

    void set_can_play_cards(bool value);
    void select_card(Card* card, Vector2 mouse_position);
    void deselect_card();
    void finish_selection();
    void play_selected_card(Enemy* target);

    void update_hovering_card(Vector2 mouse_position);
    void update_selected_card(Vector2 mouse_position);

    void update(float delta_time);

    void render_hand() const;
    void render_ui() const;

    bool is_holding_card() const {
        return m_selected_card != nullptr;
    }
};