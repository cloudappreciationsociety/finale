#include "actor.h"

#include <algorithm>
#include <cmath>

#include "audio.h"
#include "effects/actor_effects.h"
#include "effects/effect_player.h"
#include "ui/icon.h"
#include "ui/ui.h"

void Actor::play_take_damage_effect(float damage) {
    Vector2 text_origin = {m_position.x, m_position.y - m_size.y * 0.25f};

    EffectPlayer::get().play(
        new effects::TextIndicator(std::to_string(static_cast<int32_t>(damage)), text_origin, RED)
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

void Actor::play_block_effect(bool successfully_blocked) {
    if (successfully_blocked) {
        Vector2 text_origin = {m_position.x, m_position.y - m_size.y * 0.25f};

        EffectPlayer::get().play(new effects::TextIndicator("Blocked", text_origin, WHITE));

        if (this->is_alive()) {
            EffectPlayer::get().play(new effects::Flash(this, GRAY));
        }

        Audio::get().play_sound("block_damage");
    } else {
        Audio::get().play_sound("break_defense");
    }
}

void Actor::play_death_effect() {
    EffectPlayer::get().play(new effects::Death(this));
}

std::vector<ui::Tooltip> Actor::get_tooltips() const {
    std::vector<ui::Tooltip> tooltips;

    for (const auto& effect : m_status_effects) {
        const StatusEffectTooltipData data = effect->get_tooltip_data();
        tooltips.push_back(ui::Tooltip(data.display_name, data.description));
    }

    return tooltips;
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
    const float health_ratio = m_health / m_max_health;

    static constexpr Vector2 HEALTH_BAR_SIZE = {250.0f, 25.0f};
    Vector2 health_bar_top_left = {
        m_position.x - HEALTH_BAR_SIZE.x / 2.0f,
        m_position.y + (m_size.y / 2.0f) + (HEALTH_BAR_SIZE.y / 2.0f)
    };
    Vector2 health_bar_center = ui::center_from_top_left(health_bar_top_left, HEALTH_BAR_SIZE);

    // Background
    ui::rectangle(health_bar_top_left, HEALTH_BAR_SIZE, BLACK, ui::Anchor::TopLeft);

    // Overlay
    ui::rectangle(
        health_bar_top_left,
        {health_ratio * HEALTH_BAR_SIZE.x, HEALTH_BAR_SIZE.y},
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

    static constexpr float STATUS_ICON_SIZE = 50.0f;
    static constexpr float STATUS_ICON_GAP = 5.0f;
    static constexpr float STATUS_ROW_OFFSET = 10.0f;

    for (size_t i = 0; i < m_status_effects.size(); ++i) {
        const StatusEffect& effect = *m_status_effects[i];
        const Rectangle bounds = {
            health_bar_top_left.x + static_cast<float>(i) * (STATUS_ICON_SIZE + STATUS_ICON_GAP),
            health_bar_top_left.y + HEALTH_BAR_SIZE.y + STATUS_ROW_OFFSET,
            STATUS_ICON_SIZE,
            STATUS_ICON_SIZE
        };

        ui::Icon icon;
        icon.set_texture(effect.get_tooltip_data().texture)
            .set_position({bounds.x + bounds.width * 0.5f, bounds.y + bounds.height * 0.5f})
            .set_size({bounds.width, bounds.height});

        icon.m_text = TextFormat("%i", effect.get_display_number());
        icon.m_text_offset = {0.3f, 0.3f};
        icon.m_font_size = 18;
        icon.render();
    }
}

void Actor::render_tooltips() const {
    if (!this->is_alive() || !this->is_hovering(GetMousePosition())) {
        return;
    }

    ui::render_tooltip_list(
        this->get_tooltips(),
        {m_position.x - m_size.x * 0.5f, m_position.y - m_size.y * 0.5f, m_size.x, m_size.y},
        m_tooltip_placement
    );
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

    damage = this->calculate_damage_taken(damage);

    if (m_defense > 0.0f) {
        if (m_defense <= damage) {
            damage -= m_defense;
            m_defense = 0.0f;
        } else {
            m_defense = std::max(0.0f, m_defense - damage);
            damage = 0.0f;
        }

        this->play_block_effect(damage <= 0.0f);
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
    if (!this->is_alive()) {
        return;
    }

    SequenceEffect* sequence = new SequenceEffect;
    sequence->m_blocks = true;

    for (const auto& effect : m_status_effects) {
        if (!this->is_alive()) {
            break;
        }

        effect->on_start_of_turn(*sequence);
    }

    // Remove defense
    m_defense = 0.0f;

    if (sequence->effect_count() > 0) {
        EffectPlayer::get().enqueue(sequence);
    } else {
        delete sequence;
    }
}

void Actor::on_end_of_turn() {
    if (!this->is_alive()) {
        return;
    }

    SequenceEffect* sequence = new SequenceEffect;
    sequence->m_blocks = true;

    for (const auto& effect : m_status_effects) {
        if (!this->is_alive()) {
            break;
        }

        effect->on_end_of_turn(*sequence);
    }

    for (const auto& effect : m_status_effects) {
        effect->tick();
    }

    auto first_expired = std::stable_partition(
        m_status_effects.begin(),
        m_status_effects.end(),
        [](const std::unique_ptr<StatusEffect>& effect) { return !effect->is_expired(); }
    );

    std::vector<std::unique_ptr<StatusEffect>> expired;
    for (auto it = first_expired; it != m_status_effects.end(); ++it) {
        expired.push_back(std::move(*it));
    }
    m_status_effects.erase(first_expired, m_status_effects.end());

    for (const auto& effect : expired) {
        if (!this->is_alive()) {
            break;
        }

        effect->on_expired(*sequence);
    }

    if (sequence->effect_count() > 0) {
        EffectPlayer::get().enqueue(sequence);
    } else {
        delete sequence;
    }
}

bool Actor::is_hovering(Vector2 point) const {
    return (
        std::fabs(point.x - m_position.x) <= m_size.x / 2.0f
        && std::fabs(point.y - m_position.y) <= m_size.y / 2.0f
    );
}

float Actor::calculate_damage_dealt(float base) const {
    float damage = base;

    if (auto strength = dynamic_cast<Strength*>(this->get_status_effect("strength"))) {
        damage = strength->modify_damage_dealt(damage);
    }

    if (auto weak = dynamic_cast<Weak*>(this->get_status_effect("weak"))) {
        damage = weak->modify_damage_dealt(damage);
    }

    return damage;
}

float Actor::calculate_damage_taken(float base) const {
    float damage = base;

    if (auto vuln = dynamic_cast<Vulnerable*>(this->get_status_effect("vulnerable"))) {
        damage = vuln->modify_damage_taken(damage);
    }

    return damage;
}

void Actor::add_status_effect(StatusEffect* effect) {
    std::unique_ptr<StatusEffect> owned(effect);

    if (StatusEffect* existing = this->get_status_effect(effect->m_type)) {
        existing->stack(*effect);
        return;
    }

    effect->m_owner = this;

    m_status_effects.push_back(std::move(owned));
}

StatusEffect* Actor::get_status_effect(const std::string& type) const {
    for (const auto& effect : m_status_effects) {
        if (effect->m_type == type) {
            return effect.get();
        }
    }

    return nullptr;
}
