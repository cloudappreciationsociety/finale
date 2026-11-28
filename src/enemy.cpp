#include "enemy.h"

#include "asset_manager.h"
#include "effects/actor_effects.h"
#include "effects/effect_player.h"
#include "ui/icon.h"
#include "ui/ui.h"

void Intent::render(const Vector2& position, const Vector2& size) const {
    static std::unordered_map<Intent::Type, std::string> INTENT_ICONS = {
        {Intent::Type::None, "i_intent_none"},
        {Intent::Type::Attack, "i_intent_attack"},
        {Intent::Type::Defend, "i_intent_defend"},
        {Intent::Type::Buff, "i_intent_buff"},
        {Intent::Type::Debuff, "i_intent_debuff"},
    };

    ui::Icon icon;
    icon.set_texture(INTENT_ICONS.at(type))
        .set_position({position.x, position.y - (size.y / 2.0f) - 25.0f})
        .set_size({50.0f, 50.0f});

    // Render attack value
    if (type == Intent::Type::Attack) {
        icon.m_text_offset = {0.45f, 0.45f};
        icon.m_text = TextFormat("%i", static_cast<int>(value));
        icon.m_font_size = 32;
    }

    icon.render();
}

static SequenceEffect*
create_attack_effect(SequenceEffect* effect, Actor* attacker, std::function<void()> on_impact) {
    static constexpr float MOVE_TO_SECONDS = 0.35f;
    static constexpr float MOVE_BACK_SECONDS = 0.45f;

    effect->m_blocks = true;

    auto translate_to = new effects::Translate(attacker, constants::SCREEN_CENTER, MOVE_TO_SECONDS);
    translate_to->m_easing_fn = easing::in_quad;

    auto translate_back = new effects::Translate(attacker, attacker->m_position, MOVE_BACK_SECONDS);
    translate_back->m_easing_fn = easing::out_quad;

    effect->add(translate_to)->add(new CallbackEffect(std::move(on_impact)))->add(translate_back);

    return effect;
}

Enemy* Enemy::from_type(Enemy::Type type) {
    Enemy* enemy = nullptr;

    switch (type) {
        case (Enemy::Type::Skeleton): {
            enemy = new Skeleton;
        }

        default:
            break;
    }

    return enemy;
}

void Enemy::take_turn() {
    this->perform_intent();
    this->choose_intent();
    this->advance_cycle();
}

void Enemy::perform_intent() {
    SequenceEffect* turn_effect = new SequenceEffect;

    switch (m_intent.type) {
        case (Intent::Type::Attack): {
            create_attack_effect(turn_effect, this, [this]() {
                m_target->take_damage(m_intent.value);
            });

            break;
        }

        case (Intent::Type::Defend): {
            this->gain_defense(m_intent.value);
            break;
        }

        default:
            break;
    }

    if (turn_effect->effect_count() == 0) {
        turn_effect->add(new WaitEffect(0.35f));
    }

    turn_effect->m_blocks = true;
    turn_effect->add(new CallbackEffect([this]() { this->choose_intent(); }));

    EffectPlayer::get().enqueue(turn_effect);
}

void Enemy::render_ui() const {
    if (!this->should_render()) {
        return;
    }

    Actor::render_ui();

    if (this->is_alive()) {
        m_intent.render(m_position, m_size);
    }
}

// ============================================================================
// Skeleton
// ============================================================================

Skeleton::Skeleton() : Enemy(AssetManager::get().get_texture("skeleton")) {
    this->reset_health(50.0f);

    m_texture.m_is_flipped_x = true; // Face right
    m_cycle_size = 2; // Two actions

    this->choose_intent();
}

void Skeleton::choose_intent() {
    if (m_cycle_index == 0) {
        m_intent.type = Intent::Type::Attack;
        m_intent.value = 6.0f;
    } else if (m_cycle_index == 1) {
        m_intent.type = Intent::Type::Defend;
        m_intent.value = 10.0f;
    }
}
