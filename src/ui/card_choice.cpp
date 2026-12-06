#include "ui/card_choice.h"

namespace ui {

CardChoice::CardChoice(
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

bool CardChoice::update(float delta_time, const Input& input) {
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

void CardChoice::render() const {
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

} // namespace ui
