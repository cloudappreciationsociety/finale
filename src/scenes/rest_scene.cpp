#include "scenes/rest_scene.h"

#include <cmath>

#include "audio.h"
#include "effects/effect_player.h"
#include "effects/overlay_effects.h"
#include "ui/tooltip.h"
#include "ui/ui_manager.h"

RestScene::RestScene() : Scene(SceneId::Rest) {}

float RestScene::get_heal_amount() const {
    return std::ceilf(m_player->m_max_health * 0.3f);
}

void RestScene::initialize() {
    Scene::initialize();

    this->load_background("bg_rest");

    m_rest_button =
        ui::Manager::get().add(ui::LayerId::Hud, new ui::Button("Rest", {200.0f, 150.0f}));
    m_rest_button->m_icon.set_texture("ui_end_turn_btn");
    m_rest_button->set_center({constants::SCREEN_SIZE.x * 0.5f, constants::SCREEN_SIZE.y * 0.75f});
    m_rest_button->m_on_click = [this]() {
        m_player->heal(this->get_heal_amount());
        Audio::get().play_sound("rest");

        EffectPlayer::get().enqueue(new effects::FadeOut(3.5f));
        EffectPlayer::get().enqueue(new CallbackEffect([this]() {
            m_next_scene_id = SceneId::Map;
        }));
    };
}

void RestScene::update(float delta_time) {
    EffectPlayer::get().update(delta_time);
    bool is_blocked = EffectPlayer::get().is_blocking();

    m_rest_button->m_icon.m_is_enabled = !is_blocked;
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
            .set_placement(ui::TooltipPlacement::LeftBottom)
            .render(m_rest_button->m_icon);
    }
}

void RestScene::shutdown() {
    EffectPlayer::get().clear();

    ui::Manager::get().clear();
    m_rest_button = nullptr;

    m_player = nullptr;

    Scene::shutdown();
}