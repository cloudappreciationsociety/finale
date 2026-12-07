#include "scenes/merchant_scene.h"

#include "asset_manager.h"
#include "audio.h"
#include "constants.h"
#include "ui/icon.h"
#include "ui/topbar.h"
#include "ui/ui.h"
#include "ui/widgets.h"

static constexpr uint32_t MAX_MANA_PRICE = 150;

// Red "SOLD" stamp centered on something that was bought
static void draw_sold_stamp(Vector2 center, Vector2 size) {
    ui::rectangle(center, size, Fade(BLACK, 0.45f));
    ui::text_outlined("main", "SOLD", center, 56, RED, 3.0f, BLACK, ui::Anchor::Center);
}

MerchantScene::MerchantScene() : Scene(SceneId::Merchant), m_random_gen(std::random_device {}()) {}

bool MerchantScene::can_afford(uint32_t price) const {
    return m_player != nullptr && m_player->m_gold >= price;
}

void MerchantScene::stock_cards() {
    m_card_offers.clear();

    static constexpr uint32_t CARD_COLS = 3;
    static constexpr uint32_t CARD_ROWS = 2;

    const float scale = (constants::SCREEN_SIZE.y * 0.28f) / CardModel::BASE_HEIGHT;
    const float card_width = CardModel::BASE_WIDTH * scale;
    const float gap = card_width * 0.3f;
    const float first_x = constants::SCREEN_SIZE.x * 0.34f - card_width - gap;

    // 50 to 100 gold in steps of 5
    std::uniform_int_distribution<uint32_t> price_steps(10, 20);

    const std::vector<std::string> ids = Card::pick_random_card_ids(CARD_COLS * CARD_ROWS);

    for (size_t i = 0; i < ids.size(); ++i) {
        const size_t column = i % CARD_COLS;
        const size_t row = i / CARD_COLS;

        CardOffer offer;
        offer.card.reset(new Card(ids[i]));
        offer.price = price_steps(m_random_gen) * 5;

        const Vector2 position = {
            first_x + static_cast<float>(column) * (card_width + gap),
            constants::SCREEN_SIZE.y * (row == 0 ? 0.32f : 0.72f)
        };
        offer.card->set_pose(position, 0.0f, scale, true);

        m_card_offers.push_back(std::move(offer));
    }
}

void MerchantScene::initialize() {
    Scene::initialize();

    this->load_background("bg_merchant");
    Audio::get().play_music("music_shop");

    m_hovered_offer = -1;
    m_is_mana_sold = false;

    this->stock_cards();
}

void MerchantScene::buy_card(CardOffer& offer) {
    if (offer.is_sold || !this->can_afford(offer.price) || m_deck == nullptr) {
        return;
    }

    m_player->m_gold -= offer.price;
    m_deck->push_back(std::unique_ptr<Card>(new Card(offer.card->m_data.id)));
    offer.is_sold = true;
    offer.card->m_is_hovered = false;

    Audio::get().play_sound("gain_gold");
}

void MerchantScene::buy_max_mana() {
    if (m_is_mana_sold || !this->can_afford(MAX_MANA_PRICE)) {
        return;
    }

    m_player->m_gold -= MAX_MANA_PRICE;
    m_player->m_max_mana += 1;
    m_is_mana_sold = true;

    Audio::get().play_sound("gain_gold");
}

// Hover animation only; buying happens in render_ui()
void MerchantScene::update(float delta_time) {
    for (CardOffer& offer : m_card_offers) {
        offer.card->update(delta_time);
    }
}

void MerchantScene::render() const {
    Scene::render();
}

// The cards for sale, their price tags, and buying them
void MerchantScene::card_offers() {
    // Front-most unsold card under the mouse
    const Vector2 mouse = GetMousePosition();
    m_hovered_offer = -1;
    if (!ui::is_input_blocked()) {
        for (int32_t i = static_cast<int32_t>(m_card_offers.size()) - 1; i >= 0; --i) {
            const CardOffer& offer = m_card_offers[i];
            if (!offer.is_sold && offer.card->contains_point(mouse)) {
                m_hovered_offer = i;
                break;
            }
        }
    }

    for (size_t i = 0; i < m_card_offers.size(); ++i) {
        m_card_offers[i].card->m_is_hovered = (static_cast<int32_t>(i) == m_hovered_offer);
    }

    for (size_t i = 0; i < m_card_offers.size(); ++i) {
        const CardOffer& offer = m_card_offers[i];
        if (static_cast<int32_t>(i) == m_hovered_offer) {
            continue; // Drawn last, on top of its neighbors
        }

        offer.card->render();

        if (offer.is_sold) {
            draw_sold_stamp(offer.card->m_model.m_position, offer.card->m_model.m_size);
        }
    }

    // Price tags, just under where each card rests
    const float tag_offset = constants::SCREEN_SIZE.y * 0.15f + 50.0f;

    for (const CardOffer& offer : m_card_offers) {
        if (offer.is_sold) {
            continue;
        }

        const Vector2 tag_center = {
            offer.card->m_model.m_position.x,
            offer.card->m_model.m_position.y + tag_offset
        };

        ui::Icon gold_icon;
        gold_icon.set_texture("i_gold")
            .set_position({tag_center.x - 30.0f, tag_center.y})
            .set_size({40.0f, 40.0f});
        gold_icon.render();

        ui::text_outlined(
            "main",
            TextFormat("%i", static_cast<int32_t>(offer.price)),
            {tag_center.x - 5.0f, tag_center.y},
            32,
            this->can_afford(offer.price) ? WHITE : RED,
            1.5f,
            BLACK,
            ui::Anchor::CenterLeft
        );
    }

    if (m_hovered_offer >= 0) {
        CardOffer& offer = m_card_offers[m_hovered_offer];
        offer.card->render();

        if (ui::was_clicked()) {
            this->buy_card(offer);
        }
    }
}

// Max mana and Proceed down the right side
void MerchantScene::side_buttons() {
    const float column_x = constants::SCREEN_SIZE.x * 0.82f;

    ui::Icon mana_button;
    mana_button.set_texture("ui_generic_btn")
        .set_position({column_x, constants::SCREEN_SIZE.y * 0.35f})
        .set_size({380.0f, 110.0f})
        .set_text(TextFormat("+1 Max Mana (%i Gold)", MAX_MANA_PRICE));
    mana_button.m_hover_scale = 1.05f;
    mana_button.m_is_enabled = !m_is_mana_sold && this->can_afford(MAX_MANA_PRICE);

    if (ui::button(mana_button)) {
        this->buy_max_mana();
    }

    if (m_is_mana_sold) {
        draw_sold_stamp(mana_button.m_texture.m_position, mana_button.m_texture.m_size);
    } else if (ui::is_hovered(mana_button)) {
        ui::tooltip(
            ui::Tooltip("Max Mana", "Permanently gain 1 maximum mana.")
                .set_placement(ui::TooltipPlacement::LeftTop),
            mana_button
        );
    }

    if (ui::button("Proceed", {column_x, constants::SCREEN_SIZE.y * 0.82f}, {300.0f, 110.0f})) {
        m_next_scene_id = SceneId::Map;
    }
}

void MerchantScene::render_ui() {
    this->card_offers();
    this->side_buttons();
    ui::topbar(*m_player);
}

void MerchantScene::shutdown() {
    Audio::get().stop_active_music();

    m_card_offers.clear();
    m_hovered_offer = -1;

    m_player = nullptr;
    m_deck = nullptr;

    Scene::shutdown();
}
