#include "actor.h"

#include <cmath>

#include "audio.h"
#include "effects/actor_effects.h"
#include "effects/effect_player.h"
#include "ui/icon.h"
#include "ui/ui.h"

void Actor::play_take_damage_effect(float damage) {
    Vector2 text_origin = {m_position.x, m_position.y - m_size.y * 0.25f};

    EffectPlayer::get().play(
        new effects::TextIndicator(std::to_string(static_cast<int>(damage)), text_origin, RED)
    );

    if (this->is_alive()) {
        EffectPlayer::get().play(new effects::Flash(this, RED));
    }

    EffectPlayer::get().play(new effects::Shake(this, damage));

    if (damage > 15.0f) {
        Audio::get().play_sound("heavy_damage");
    } else {
        Audio::get().play_sound("light_damage");
    }
}

void Actor::play_death_effect() {
    EffectPlayer::get().play(new effects::Death(this));
}

void Actor::update(float delta_time) {
    if (!this->should_update()) {
        return;
    }

    if (!this->is_alive()) {
        return;
    }

    if (this->should_animate()) {
        // Start or return to idle animation
        if (!m_texture.is_animating() || m_texture.m_animator.is_finished()) {
            m_texture.set_animation("idle");
        }

        m_texture.animate(delta_time);
    }
}

void Actor::render() const {
    if (!this->should_render()) {
        return;
    }

    Entity::render();
}

// TODO
void Actor::render_ui() const {
    float health_ratio = m_health / m_max_health;

    Vector2 health_bar_size = {250.0f, 25.0f};
    Vector2 health_bar_top_left = {
        m_position.x - health_bar_size.x / 2.0f,
        m_position.y + (m_size.y / 2.0f) + (health_bar_size.y / 2.0f)
    };
    Vector2 health_bar_center = ui::center_from_top_left(health_bar_top_left, health_bar_size);

    // Background
    ui::rectangle(health_bar_top_left, health_bar_size, BLACK, ui::Anchor::TopLeft);

    // Overlay
    ui::rectangle(
        health_bar_top_left,
        {health_ratio * health_bar_size.x, health_bar_size.y},
        (m_defense == 0.0f) ? RED : GRAY,
        ui::Anchor::TopLeft
    );

    // Health info
    ui::text_outlined(
        "main",
        this->is_alive() ? TextFormat(
                               "%i/%i",
                               static_cast<int32_t>(std::ceil(m_health)),
                               static_cast<int32_t>(std::ceil(m_max_health))
                           )
                         : "Dead",
        health_bar_center,
        24,
        WHITE,
        1.5f,
        BLACK
    );

    if (m_defense > 0.0f) {
        ui::Icon defense_icon;
        defense_icon.set_texture("i_defense")
            .set_position({health_bar_top_left.x, health_bar_center.y})
            .set_size({75.0f, 75.0f});

        defense_icon.m_text = TextFormat("%i", static_cast<int32_t>(std::ceil(m_defense)));
        defense_icon.render();
    }
}

void Actor::gain_defense(float amount) {
    if (m_defense == 0.0f) {
        Audio::get().play_sound("equip_defense");
    } else {
        Audio::get().play_sound("gain_defense");
    }

    m_defense += amount;
}

void Actor::heal(float amount) {
    m_health = std::ceilf(std::min(m_max_health, m_health + amount));
}

void Actor::take_damage(float damage) {
    if (!this->is_alive()) {
        return;
    }

    if (m_defense > 0.0f) {
        if (m_defense <= damage) {
            damage -= m_defense;
            m_defense = 0.0f;

            Audio::get().play_sound("break_defense");
        } else {
            m_defense = std::max(0.0f, m_defense - damage);
            damage = 0.0f;

            Audio::get().play_sound("block_damage");
        }
    }

    if (damage > 0.0f) {
        m_health = std::max(0.0f, m_health - damage);

        this->play_take_damage_effect(damage);

        if (!this->is_alive()) {
            this->play_death_effect();
        }
    }
}

void Actor::on_start_of_turn() {
    // Remove defense
    m_defense = 0.0f;
}

void Actor::on_end_of_turn() {}

bool Actor::is_hovering(Vector2 point) const {
    return (
        std::fabs(point.x - m_position.x) <= m_size.x / 2.0f
        && std::fabs(point.y - m_position.y) <= m_size.y / 2.0f
    );
}
