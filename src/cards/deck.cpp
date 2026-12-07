#include "cards/deck.h"

#include "effects/effect_player.h"
#include "ui/tooltip.h"
#include "ui/widgets.h"

static constexpr uint32_t MAX_HAND_SIZE = 10;

static constexpr float ANGLE_STEP = 6.0f; // Degrees between neighboring cards
static constexpr float MAX_ARC = 42.0f; // The whole fan never spans more than this many degrees

class Fan {
public:
    int32_t m_count;
    float m_card_height;
    float m_scale; // Card scale
    float m_radius;
    float m_step; // Degrees between neighboring cards
    Vector2 m_pivot; // Center of the arc, below the screen

public:
    Fan(int32_t count) :
        m_count(count),
        m_card_height(constants::SCREEN_SIZE.y * 0.25f),
        m_scale(m_card_height / CardModel::BASE_HEIGHT),
        m_radius(constants::SCREEN_SIZE.y * 0.95f),
        m_step((count > 1) ? std::min(ANGLE_STEP, MAX_ARC / static_cast<float>(count - 1)) : 0.0f),
        m_pivot(
            {constants::SCREEN_CENTER.x,
             constants::SCREEN_SIZE.y - (m_card_height * 0.25f) + m_radius}
        ) {}

    // Get degrees from the middle of the fan from hand index
    float degrees_of(int32_t index) const {
        return (static_cast<float>(index) - static_cast<float>(m_count - 1) / 2.0f) * m_step;
    }

    Vector2 position_at(float degrees) const {
        float radians = degrees * DEG2RAD;

        return {m_pivot.x + m_radius * std::sin(radians), m_pivot.y - m_radius * std::cos(radians)};
    }

    // The same spot, lifted so the card is fully on screen once it has been enlarged
    Vector2 raised(Vector2 position) const {
        float limit = constants::SCREEN_SIZE.y * 0.99f - m_card_height * Card::HOVER_SCALE / 2.0f;

        return {position.x, std::min(position.y, limit)};
    }
};

Deck::Deck() : m_random_gen(std::random_device {}()) {
    // Draw pile
    m_draw_pile_icon.set_texture("i_card_pile")
        .set_position({constants::SCREEN_SIZE.x * 0.1f, constants::SCREEN_SIZE.y * 0.9f})
        .set_size({100.0f, 100.0f});

    m_draw_pile_icon.m_texture.m_is_flipped_x = true;
    m_draw_pile_icon.m_text_offset = {0.35f, 0.35f};
    m_draw_pile_icon.m_font_size = 36;

    // Discard pile
    m_discard_pile_icon.set_texture("i_card_pile")
        .set_position({constants::SCREEN_SIZE.x * (1.0f - 0.1f), constants::SCREEN_SIZE.y * 0.9f})
        .set_size({100.0f, 100.0f});

    m_discard_pile_icon.m_text_offset = {-0.35f, 0.35f};
    m_discard_pile_icon.m_font_size = 36;
    m_discard_pile_icon.m_texture.m_tint = Fade(WHITE, 0.5f);
}

void Deck::shuffle_cards(std::vector<Card*>& cards) {
    std::shuffle(cards.begin(), cards.end(), m_random_gen);
}

bool Deck::is_aiming() const {
    if (!m_selected_card) {
        return false;
    }

    return m_selected_card->m_data.target_type != CardTargetType::None;
}

void Deck::reset() {
    m_draw_pile.clear();
    m_discard_pile.clear();
    m_hand.clear();

    m_cards_to_draw = 0;

    m_selected_card = nullptr;
    m_hovering_card = nullptr;
    m_aim_target = nullptr;
}

void Deck::set_cards(const std::vector<std::unique_ptr<Card>>& cards) {
    this->reset();

    for (const auto& card : cards) {
        m_draw_pile.push_back(card.get());
    }

    this->shuffle_cards(m_draw_pile);
}

void Deck::draw_cards(uint32_t count) {
    this->queue_draw(count);
}

void Deck::draw_cards() {
    static constexpr uint32_t BASE_DRAW_COUNT = 5;

    this->draw_cards(BASE_DRAW_COUNT);
}

void Deck::queue_draw(uint32_t count) {
    m_cards_to_draw += count;

    if (m_cards_to_draw == 0) {
        return;
    }

    static constexpr float DRAW_INTERVAL = 0.15f;

    SequenceEffect* sequence = new SequenceEffect;
    for (uint32_t i = 0; i < m_cards_to_draw; ++i) {
        sequence
            ->add(new CallbackEffect([this]() {
                if (this->draw_card()) {
                    --m_cards_to_draw;
                } else {
                    m_cards_to_draw = 0;
                }
            }))
            ->add(new WaitEffect(DRAW_INTERVAL));
    }

    EffectPlayer::get().enqueue(sequence);
}

bool Deck::draw_card() {
    if (m_draw_pile.empty()) {
        if (m_discard_pile.empty()) {
            return false;
        }

        // Out of cards: the discard pile becomes the new, shuffled, draw pile
        m_draw_pile = m_discard_pile;
        m_discard_pile.clear();
        this->shuffle_cards(m_draw_pile);
    }

    Card* card = m_draw_pile.back();
    m_draw_pile.pop_back();

    // Discard any cards we cannot fit
    if (m_hand.size() >= MAX_HAND_SIZE) {
        m_discard_pile.push_back(card);
        return true;
    }

    card->m_is_hovered = false;
    card->set_pose(m_draw_pile_icon.m_texture.m_position, 0.0f, 0.125f, true);

    m_hand.push_back(card);
    this->layout_hand();

    return true;
}

void Deck::discard_hand() {
    for (Card* card : m_hand) {
        card->m_is_hovered = false;
        m_discard_pile.push_back(card);
    }

    m_hand.clear();

    m_hovering_card = nullptr;
    m_cards_to_draw = 0;
}

void Deck::layout_hand() {
    const int32_t count = static_cast<int32_t>(m_hand.size());
    if (count == 0) {
        return;
    }

    const Fan fan(count);

    int32_t hovered = -1;
    for (int32_t i = 0; i < count; ++i) {
        if (m_hand[i] == m_hovering_card) {
            hovered = i;
        }
    }

    for (int32_t i = 0; i < count; ++i) {
        Card* card = m_hand[i];
        float degrees = fan.degrees_of(i);

        if (card == m_selected_card) {
            continue;
        }

        if (i == hovered) {
            // Straighten, lift, and draw above every other card
            card->set_pose(fan.raised(fan.position_at(degrees)), 0.0f, fan.m_scale);
            card->get_model().m_z_index = count;
            continue;
        }

        // Push cards near the hovered one away
        if (hovered >= 0) {
            static constexpr float PUSH_ANGLE = 5.0f;
            static constexpr float PUSH_FALLOFF = 0.75f;

            int32_t distance = std::abs(i - hovered);
            float push = PUSH_ANGLE * std::pow(PUSH_FALLOFF, static_cast<float>(distance - 1));

            degrees += (i > hovered) ? push : -push;
        }

        card->set_pose(fan.position_at(degrees), degrees, fan.m_scale);
        card->get_model().m_z_index = i;
    }
}

void Deck::set_can_play_cards(bool value) {
    m_can_play_cards = value;

    if (!m_can_play_cards) {
        m_select_offset = {0.0f, 0.0f};
        m_selected_card = nullptr;
        m_aim_target = nullptr;
    }
}

void Deck::select_card(Card* card, Vector2 mouse_position) {
    m_selected_card = card;
    // Stop the neighbors from sliding away but keep the card enlarged as if hovered
    m_hovering_card = nullptr;
    card->m_is_hovered = true;

    const Vector2 position = card->get_model().m_position;
    m_select_offset = {position.x - mouse_position.x, position.y - mouse_position.y};

    m_aim_target = nullptr;
}

void Deck::deselect_card() {
    if (m_selected_card != nullptr) {
        m_selected_card->m_is_hovered = false;
    }

    m_selected_card = nullptr;
    m_aim_target = nullptr;
}

void Deck::finish_selection() {
    static constexpr float PLAY_LINE = 0.75f;

    Card* card = m_selected_card;
    bool can_play = card->can_play();

    if (this->is_aiming()) {
        // A targeted card can only be played on an enemy
        if (can_play && m_aim_target != nullptr) {
            this->play_selected_card(m_aim_target);
            return;
        }
    } else if (can_play && card->get_model().m_position.y < constants::SCREEN_SIZE.y * PLAY_LINE) {
        // Any other card is played by dropping it above the play line
        this->play_selected_card(nullptr);
        return;
    }

    this->deselect_card();
}

void Deck::play_selected_card(Enemy* target) {
    Card* card = m_selected_card;
    m_hand.erase(std::remove(m_hand.begin(), m_hand.end(), card), m_hand.end());

    if (card->should_discard_on_play()) {
        m_discard_pile.push_back(card);
    }

    this->deselect_card();

    card->play(target);
}

void Deck::update_selected_card(Vector2 mouse_position) {
    const bool pressed = IsMouseButtonPressed(MOUSE_BUTTON_LEFT);

    // We clicked on the hovering card, so select it
    if (m_selected_card == nullptr) {
        if (pressed && m_hovering_card != nullptr && m_hovering_card->can_play()) {
            this->select_card(m_hovering_card, mouse_position);
        }

        return; // The card will follow the mouse next frame
    }

    // Right click deselects
    if (IsMouseButtonPressed(MOUSE_BUTTON_RIGHT)) {
        this->deselect_card();
        return;
    }

    Card* card = m_selected_card;
    static constexpr float SELECTED_SCALE = 0.95f;

    if (this->is_aiming()) {
        // Glide to a spot above the hand and let the arrow do the aiming
        const Vector2 anchor = {constants::SCREEN_CENTER.x, constants::SCREEN_SIZE.y * 0.85};
        card->set_pose(anchor, 0.0f, SELECTED_SCALE);
    } else {
        // Stick to the mouse, keeping the spot it was selected
        card->set_pose(
            {mouse_position.x + m_select_offset.x, mouse_position.y + m_select_offset.y},
            0.0f,
            SELECTED_SCALE,
            true
        );
    }

    // The held card is above everything, including the hovered card
    card->get_model().m_z_index = static_cast<int32_t>(m_hand.size()) + 1;

    // Play the card or cancel if we clicked again
    if (pressed) {
        this->finish_selection();
    }
}

void Deck::update_hovering_card(Vector2 mouse_position) {
    const int32_t count = static_cast<int32_t>(m_hand.size());
    const Fan fan(count);

    Card* hovered = nullptr;

    // The hovered card has been raised and enlarged, so while the mouse is still on it,
    // it keeps priority over the slots of the cards beside it.
    for (int32_t i = 0; i < count; ++i) {
        if (m_hand[i] != m_hovering_card) {
            continue;
        }

        Vector2 raised = fan.raised(fan.position_at(fan.degrees_of(i)));
        if (CardModel::pose_contains_point(
                raised,
                0.0f,
                fan.m_scale * Card::HOVER_SCALE,
                mouse_position
            )) {
            hovered = m_hovering_card;
        }
    }

    // Otherwise test the resting slots from the right: the rightmost card is on top
    for (int32_t i = count - 1; i >= 0 && hovered == nullptr; --i) {
        float degrees = fan.degrees_of(i);

        if (CardModel::pose_contains_point(
                fan.position_at(degrees),
                degrees,
                fan.m_scale,
                mouse_position
            )) {
            hovered = m_hand[i];
        }
    }

    if (hovered != m_hovering_card) {
        if (m_hovering_card != nullptr) {
            m_hovering_card->m_is_hovered = false;
        }

        if (hovered != nullptr) {
            hovered->m_is_hovered = true;
        }

        m_hovering_card = hovered;
    }
}

void Deck::update(float delta_time) {
    const Vector2 mouse_position = GetMousePosition();

    if (!m_selected_card) {
        this->update_hovering_card(mouse_position);
    }

    if (m_can_play_cards) {
        this->update_selected_card(mouse_position);
    }

    this->layout_hand();

    for (const auto& card : m_hand) {
        card->update(delta_time);
    }
}

void Deck::render_hand() const {
    std::vector<Card*> ordered = m_hand;

    std::stable_sort(ordered.begin(), ordered.end(), [](Card* a, Card* b) {
        return a->get_model().m_z_index < b->get_model().m_z_index;
    });

    for (Card* card : ordered) {
        card->render();
    }
}

void Deck::render_ui() const {
    ui::Icon draw_pile = m_draw_pile_icon;
    draw_pile.m_text = TextFormat("%i", static_cast<int32_t>(m_draw_pile.size()));
    draw_pile.render();

    if (ui::is_hovered(draw_pile)) {
        ui::tooltip(
            ui::Tooltip(
                "Draw Pile",
                "All cards in your deck start here.\n"
                "Cards drawn are drawn from this pile.\n"
                "If this is empty, your Discard Pile is shuffled into it."
            )
                .set_placement(ui::TooltipPlacement::RightTop),
            draw_pile
        );
    }

    ui::Icon discard_pile = m_discard_pile_icon;
    discard_pile.m_text = TextFormat("%i", static_cast<int32_t>(m_discard_pile.size()));
    discard_pile.render();

    if (ui::is_hovered(discard_pile)) {
        ui::tooltip(
            ui::Tooltip(
                "Discard Pile",
                "Where cards from your hand go at the end of your turn.\n"
                "If you try to draw cards when your Draw Pile is empty, your entire Discard Pile is shuffled into it."
            )
                .set_placement(ui::TooltipPlacement::LeftTop),
            discard_pile
        );
    }
}
