#include "scenes/rest_scene.h"

#include <cmath>

#include "audio.h"
#include "effects/effect_player.h"
#include "effects/overlay_effects.h"
#include "ui/icon.h"
#include "ui/topbar.h"
#include "ui/widgets.h"

RestScene::RestScene() : Scene(SceneId::Rest) {}

float RestScene::get_heal_amount() const {
    return std::ceil(m_player->m_max_health * 0.3f);
}

// Fade out, then back to the map
void RestScene::leave(float fade_seconds) {
    m_has_chosen = true;

    EffectPlayer::get().enqueue(new effects::FadeOut(fade_seconds));
    EffectPlayer::get().enqueue(new CallbackEffect([this]() { m_next_scene_id = SceneId::Map; }));
}

void RestScene::initialize() {
    Scene::initialize();

    this->load_background("bg_rest");
    Audio::get().play_music("music_rest");

    m_has_chosen = false;
    m_card_choice.close();
}

void RestScene::update(float delta_time) {
    EffectPlayer::get().update(delta_time);
}

void RestScene::render() const {
    Scene::render();
}

void RestScene::render_ui() {
    // Disable buttons when we're choosing a card
    ui::set_input_blocked(m_card_choice.is_open());

    ui::Icon rest_button;
    rest_button.set_texture("ui_end_turn_btn")
        .set_position({constants::SCREEN_SIZE.x * 0.5f, constants::SCREEN_SIZE.y * 0.75f})
        .set_size({200.0f, 150.0f})
        .set_text("Rest");
    rest_button.m_hover_scale = 1.05f;
    rest_button.m_is_enabled = !m_has_chosen;

    ui::Icon cook_button = rest_button;
    cook_button.set_position({constants::SCREEN_SIZE.x * 0.5f, constants::SCREEN_SIZE.y * 0.825f})
        .set_text("Cook");

    if (ui::button(rest_button)) {
        m_player->heal(this->get_heal_amount());
        Audio::get().stop_active_music();
        Audio::get().play_sound("rest");
        this->leave(2.0f);
    }

    if (!m_has_chosen && ui::is_hovered(rest_button)) {
        ui::tooltip(
            ui::Tooltip(
                "Rest",
                TextFormat(
                    "Heal 30%% of your maximum HP (%i)",
                    static_cast<int32_t>(this->get_heal_amount())
                )
            )
                .set_placement(ui::TooltipPlacement::RightTop),
            rest_button
        );
    }

    if (ui::button(cook_button)) {
        m_card_choice.open(Card::pick_random_card_ids(3));
    }

    if (!m_has_chosen && ui::is_hovered(cook_button)) {
        ui::tooltip(
            ui::Tooltip("Cook", "Add a card to your deck")
                .set_placement(ui::TooltipPlacement::RightTop),
            cook_button
        );
    }

    ui::topbar(*m_player);

    ui::set_input_blocked(false);

    // Skipping leaves both options open
    const std::string card_id = m_card_choice.run();
    if (!card_id.empty()) {
        m_deck->push_back(std::unique_ptr<Card>(new Card(card_id)));
        this->leave(1.0f);
    }
}

void RestScene::shutdown() {
    Audio::get().stop_active_music();
    EffectPlayer::get().clear();

    m_card_choice.close();

    m_player = nullptr;
    m_deck = nullptr;

    Scene::shutdown();
}
