#include "scenes/merchant_scene.h"

#include "asset_manager.h"
#include "audio.h"
#include "constants.h"
#include "ui/icon.h"
#include "ui/tooltip.h"
#include "ui/ui.h"
#include "ui/ui_manager.h"

static constexpr uint32_t MAX_MANA_PRICE = 150;

// Red "SOLD" stamp centered on something that was bought
static void draw_sold_stamp(Vector2 center, Vector2 size) {
    ui::rectangle(center, size, Fade(BLACK, 0.45f));
    ui::text_outlined("main", "SOLD", center, 56, RED, 3.0f, BLACK, ui::Anchor::Center);
}

class SoldStamp: public ui::Element {
private:
    const ui::Button* m_button;

public:
    explicit SoldStamp(const ui::Button* button) : m_button(button) {}

    void render() const override {
        draw_sold_stamp(m_button->m_icon.m_texture.m_position, m_button->get_size());
    }
};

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

void MerchantScene::create_buttons() {
    ui::Manager& manager = ui::Manager::get();
    const float column_x = constants::SCREEN_SIZE.x * 0.82f;

    m_mana_button = manager.add(
        ui::LayerId::Hud,
        new ui::Button(TextFormat("+1 Max Mana (%i Gold)", MAX_MANA_PRICE), {380.0f, 110.0f})
    );
    m_mana_button->set_center({column_x, constants::SCREEN_SIZE.y * 0.35f});
    m_mana_button->m_on_click = [this]() { this->buy_max_mana(); };

    m_proceed_button = manager.add(ui::LayerId::Hud, new ui::Button("Proceed", {300.0f, 110.0f}));
    m_proceed_button->set_center({column_x, constants::SCREEN_SIZE.y * 0.82f});
    m_proceed_button->m_on_click = [this]() { m_next_scene_id = SceneId::Map; };
}

void MerchantScene::initialize() {
    Scene::initialize();

    this->load_background("bg_merchant");
    Audio::get().play_music("music_shop");

    m_hovered_offer = -1;
    m_is_mana_sold = false;

    this->stock_cards();
    this->create_buttons();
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

    m_mana_button->m_icon.reset_state();
    ui::Manager::get().add(ui::LayerId::Hud, new SoldStamp(m_mana_button));

    Audio::get().play_sound("gain_gold");
}

void MerchantScene::update(float delta_time) {
    const bool accepts_input = !ui::Manager::get().is_input_blocked(ui::LayerId::Hud);
    const Vector2 mouse = GetMousePosition();

    m_hovered_offer = -1;
    if (accepts_input) {
        for (int32_t i = static_cast<int32_t>(m_card_offers.size()) - 1; i >= 0; --i) {
            const CardOffer& offer = m_card_offers[i];
            if (!offer.is_sold && offer.card->contains_point(mouse)) {
                m_hovered_offer = i;
                break;
            }
        }
    }

    for (size_t i = 0; i < m_card_offers.size(); ++i) {
        CardOffer& offer = m_card_offers[i];
        offer.card->m_is_hovered = (static_cast<int32_t>(i) == m_hovered_offer);
        offer.card->update(delta_time);
    }

    if (m_hovered_offer >= 0 && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
        this->buy_card(m_card_offers[m_hovered_offer]);
    }

    m_mana_button->m_icon.m_is_enabled = !m_is_mana_sold && this->can_afford(MAX_MANA_PRICE);
}

void MerchantScene::render() const {
    Scene::render();
}

void MerchantScene::render_ui() const {
    for (size_t i = 0; i < m_card_offers.size(); ++i) {
        const CardOffer& offer = m_card_offers[i];
        if (static_cast<int32_t>(i) == m_hovered_offer) {
            continue;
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
        m_card_offers[m_hovered_offer].card->render();
    }

    if (!m_is_mana_sold && m_mana_button->m_icon.contains_point(GetMousePosition())) {
        ui::Tooltip("Max Mana", "Permanently gain 1 maximum mana.")
            .set_placement(ui::TooltipPlacement::LeftTop)
            .render(m_mana_button->m_icon);
    }
}

void MerchantScene::shutdown() {
    Audio::get().stop_active_music();

    ui::Manager::get().clear();
    m_mana_button = nullptr;
    m_proceed_button = nullptr;

    m_card_offers.clear();
    m_hovered_offer = -1;

    m_player = nullptr;
    m_deck = nullptr;

    Scene::shutdown();
}