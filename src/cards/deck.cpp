#include "cards/deck.h"

static Vector2 draw_pile_position() {
    return {constants::SCREEN_SIZE.x * 0.1f, constants::SCREEN_SIZE.y * 0.9f};
}

static Vector2 discard_pile_position() {
    return {constants::SCREEN_SIZE.x * (1.0f - 0.1f), constants::SCREEN_SIZE.y * 0.9f};
}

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

Deck::Deck() : m_random_gen(std::random_device {}()) {}

void Deck::shuffle_cards(std::vector<Card*>& cards) {
    std::shuffle(cards.begin(), cards.end(), m_random_gen);
}

void Deck::reset() {
    m_draw_pile.clear();
    m_discard_pile.clear();
    m_hand.clear();
}

void Deck::set_cards(const std::vector<std::unique_ptr<Card>>& cards) {
    this->reset();

    for (const auto& card : cards) {
        m_draw_pile.push_back(card.get());
    }

    this->shuffle_cards(m_draw_pile);
}

void Deck::draw_cards() {
    static constexpr uint32_t BASE_DRAW_COUNT = 5;

    uint32_t draw_count = BASE_DRAW_COUNT;
    this->queue_draw(draw_count);
}

void Deck::queue_draw(uint32_t count) {
    m_cards_to_draw += count;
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

    static constexpr float DRAWN_CARD_START_SCALE = 0.12;
    card->m_is_hovered = false;
    card->set_pose(draw_pile_position(), 0.0f, DRAWN_CARD_START_SCALE, true);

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

void Deck::update(float delta_time) {
    static constexpr float DRAW_INTERVAL = 0.12f;
    if (m_cards_to_draw > 0) {
        m_draw_timer -= delta_time;

        if (m_draw_timer <= 0.0f) {
            m_draw_timer = DRAW_INTERVAL;

            if (this->draw_card()) {
                --m_cards_to_draw;
            } else {
                m_cards_to_draw = 0;
            }
        }
    }

    const Vector2 mouse_position = GetMousePosition();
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
    // Draw pile
    ui::Icon draw_pile_icon("i_card_pile");
    draw_pile_icon.m_texture.m_position = draw_pile_position();
    draw_pile_icon.m_texture.m_size = {100.0f, 100.0f};
    draw_pile_icon.m_texture.m_is_flipped_x = true;
    draw_pile_icon.render();

    ui::text_outlined(
        "main",
        TextFormat("%i", m_draw_pile.size()),
        {draw_pile_icon.m_texture.m_position.x + draw_pile_icon.m_texture.m_size.x * 0.35f,
         draw_pile_icon.m_texture.m_position.y + draw_pile_icon.m_texture.m_size.y * 0.35f},
        36,
        WHITE,
        1.5f,
        BLACK
    );

    // Discard pile
    ui::Icon discard_pile_icon("i_card_pile");
    discard_pile_icon.m_texture.m_position = discard_pile_position();
    discard_pile_icon.m_texture.m_size = {100.0f, 100.0f};
    discard_pile_icon.m_texture.m_tint = Fade(WHITE, 0.5f);
    discard_pile_icon.render();

    ui::text_outlined(
        "main",
        TextFormat("%i", m_discard_pile.size()),
        {discard_pile_icon.m_texture.m_position.x - discard_pile_icon.m_texture.m_size.x * 0.35f,
         discard_pile_icon.m_texture.m_position.y + discard_pile_icon.m_texture.m_size.y * 0.35f},
        36,
        WHITE,
        1.5f,
        BLACK
    );
}
