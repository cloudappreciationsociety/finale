#include "ui/card_choice.h"

#include "constants.h"
#include "ui/ui.h"
#include "ui/widgets.h"

namespace ui {

void CardChoice::open(const std::vector<std::string>& card_ids) {
    m_cards.clear();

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
        card->set_pose({cursor_x, constants::SCREEN_CENTER.y}, 0.0f, scale, true);
        cursor_x += card_width + gap;
    }
}

void CardChoice::close() {
    m_cards.clear();
}

std::string CardChoice::run() {
    if (!this->is_open()) {
        return "";
    }

    ui::dim_screen();

    ui::text_outlined(
        "main",
        "Choose a card",
        {constants::SCREEN_CENTER.x, constants::SCREEN_SIZE.y * 0.15f},
        56,
        WHITE,
        2.0f,
        BLACK
    );

    // Front-most card under the mouse
    const Vector2 mouse = GetMousePosition();
    Card* hovered = nullptr;
    if (!ui::is_input_blocked()) {
        for (size_t i = m_cards.size(); i > 0 && hovered == nullptr; --i) {
            if (m_cards[i - 1]->contains_point(mouse)) {
                hovered = m_cards[i - 1].get();
            }
        }
    }

    for (auto& card : m_cards) {
        card->m_is_hovered = (card.get() == hovered);
        card->update(GetFrameTime());
    }

    // The hovered card last, so it's on top
    for (const auto& card : m_cards) {
        if (card.get() != hovered) {
            card->render();
        }
    }
    if (hovered != nullptr) {
        hovered->render();
    }

    if (ui::button(
            "Skip",
            {constants::SCREEN_CENTER.x, constants::SCREEN_SIZE.y * 0.85f},
            {250.0f, 100.0f}
        )) {
        this->close();
        return "";
    }

    if (hovered != nullptr && ui::was_clicked()) {
        const std::string chosen = hovered->m_data.id;
        this->close();
        return chosen;
    }

    return "";
}

} // namespace ui
