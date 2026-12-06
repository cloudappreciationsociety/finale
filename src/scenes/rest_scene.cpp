#include "scenes/rest_scene.h"

#include <cmath>

#include "audio.h"
#include "effects/effect_player.h"
#include "effects/overlay_effects.h"
#include "ui/card_choice.h"
#include "ui/tooltip.h"
#include "ui/ui_manager.h"

RestScene::RestScene() : Scene(SceneId::Rest) {}

float RestScene::get_heal_amount() const {
    return std::ceilf(m_player->m_max_health * 0.3f);
}

void RestScene::initialize() {
    Scene::initialize();

    this->load_background("bg_rest");
    Audio::get().play_music("music_rest");

    m_rest_button =
        ui::Manager::get().add(ui::LayerId::Hud, new ui::Button("Rest", {200.0f, 150.0f}));
    m_rest_button->m_icon.set_texture("ui_end_turn_btn");
    m_rest_button->set_center({constants::SCREEN_SIZE.x * 0.5f, constants::SCREEN_SIZE.y * 0.75f});
    m_rest_button->m_on_click = [this]() {
        m_player->heal(this->get_heal_amount());
        Audio::get().stop_active_music();
        Audio::get().play_sound("rest");

        EffectPlayer::get().enqueue(new effects::FadeOut(2.0f));
        EffectPlayer::get().enqueue(new CallbackEffect([this]() {
            m_next_scene_id = SceneId::Map;
        }));
    };

    m_card_choice_button =
        ui::Manager::get().add(ui::LayerId::Hud, new ui::Button("Cook", {200.0f, 150.0f}));
    m_card_choice_button->m_icon.set_texture("ui_end_turn_btn");
    m_card_choice_button->set_center(
        {constants::SCREEN_SIZE.x * 0.5f, constants::SCREEN_SIZE.y * 0.825f}
    );
    m_card_choice_button->m_on_click = [this]() {
        const auto ids = Card::pick_random_card_ids(3);

        // Claimed only when a card is picked; skipping leaves the button there
        ui::Manager::get().add(
            ui::LayerId::Popup,
            new ui::CardChoice(ids, [this](const std::string& card_id) {
                m_deck->push_back(std::unique_ptr<Card>(new Card(card_id)));

                EffectPlayer::get().enqueue(new effects::FadeOut(1.0f));
                EffectPlayer::get().enqueue(new CallbackEffect([this]() {
                    m_next_scene_id = SceneId::Map;
                }));
            })
        );
    };
}

void RestScene::update(float delta_time) {
    EffectPlayer::get().update(delta_time);
    bool is_blocked = EffectPlayer::get().is_blocking();

    m_rest_button->m_icon.m_is_enabled = !is_blocked;
    m_card_choice_button->m_icon.m_is_enabled = !is_blocked;
}

void RestScene::render() const {
    Scene::render();
}

void RestScene::render_ui() const {
    if (m_rest_button->m_icon.m_is_hovered) {
        ui::Tooltip(
            "Rest",
            TextFormat(
                "Heal 30%% of your maximum HP (%i)",
                static_cast<int32_t>(this->get_heal_amount())
            )
        )
            .set_placement(ui::TooltipPlacement::RightTop)
            .render(m_rest_button->m_icon);
    }

    if (m_card_choice_button->m_icon.m_is_hovered) {
        ui::Tooltip("Cook", "Add a card to your deck")
            .set_placement(ui::TooltipPlacement::RightTop)
            .render(m_card_choice_button->m_icon);
    }
}

void RestScene::shutdown() {
    Audio::get().stop_active_music();
    EffectPlayer::get().clear();

    ui::Manager::get().clear();
    m_rest_button = nullptr;
    m_card_choice_button = nullptr;

    m_player = nullptr;
    m_deck = nullptr;

    Scene::shutdown();
}