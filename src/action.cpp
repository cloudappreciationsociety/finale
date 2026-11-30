#include "action.h"

#include <unordered_map>

#include "actor.h"
#include "constants.h"
#include "effects/actor_effects.h"
#include "effects/effect_player.h"
#include "ui/icon.h"
#include "ui/ui.h"

static int32_t get_actual_damage(const Actor* owner, const Actor* target, float base) {
    float damage = base;

    if (owner != nullptr) {
        damage = owner->calculate_damage_dealt(damage);
    }
    if (target != nullptr) {
        damage = target->calculate_damage_taken(damage);
    }

    return static_cast<int32_t>(damage);
}

// ============================================================================
// Intent
// ============================================================================

void Intent::render(const Vector2& position, const Vector2& size) const {
    static std::unordered_map<Intent::Type, std::string> INTENT_ICONS = {
        {Intent::Type::Unknown, "i_intent_none"},
        {Intent::Type::Attack, "i_intent_attack"},
        {Intent::Type::Defend, "i_intent_defend"},
        {Intent::Type::Buff, "i_intent_buff"},
        {Intent::Type::Debuff, "i_intent_debuff"},
    };

    if (type == Intent::Type::None) {
        return;
    }

    ui::Icon icon;
    icon.set_texture(INTENT_ICONS.at(type))
        .set_position({position.x, position.y - (size.y / 2.0f) - 25.0f})
        .set_size({50.0f, 50.0f});

    // Render attack value
    if (!value.empty()) {
        icon.m_text_offset = {0.45f, 0.45f};
        icon.m_text = value;
        icon.m_font_size = 32;
    }

    icon.render();
}

std::string Intent::get_tooltip_header() const {
    std::string header = "Intent: ";

    switch (type) {
        case (Intent::Type::Attack): {
            header += "Attack";
            break;
        }

        case (Intent::Type::Defend): {
            header += "Defend";
            break;
        }
        case (Intent::Type::Buff): {
            header += "Buff";
            break;
        }
        case (Intent::Type::Debuff): {
            header += "Debuff";
            break;
        }
        default: {
            header += "Unknown";
            break;
        }
    }

    return header;
}

// ============================================================================
// Action
// ============================================================================

void Action::perform(Actor* owner, Actor* target) const {
    SequenceEffect* sequence = new SequenceEffect;
    sequence->m_blocks = true;

    this->build(sequence, owner, target);

    // Default: delay
    if (sequence->effect_count() == 0) {
        sequence->add(new WaitEffect(0.35f));
    }

    EffectPlayer::get().enqueue(sequence);
}

static void build_attack(
    SequenceEffect* sequence,
    Actor* owner,
    Actor* target,
    std::function<void(SequenceEffect*, Actor*, Actor*)> attack_fn
) {
    static constexpr float MOVE_TO_SECONDS = 0.35f;
    static constexpr float MOVE_BACK_SECONDS = 0.45f;

    if (target == nullptr) {
        return;
    }

    auto translate_to = new effects::Translate(owner, constants::SCREEN_CENTER, MOVE_TO_SECONDS);
    translate_to->m_easing_fn = easing::in_quad;

    auto translate_back = new effects::Translate(owner, owner->m_position, MOVE_BACK_SECONDS);
    translate_back->m_easing_fn = easing::out_quad;

    sequence->add(translate_to);
    attack_fn(sequence, owner, target);
    sequence->add(translate_back);
}

// ============================================================================
// AttackAction
// ============================================================================

Intent AttackAction::get_intent(const Actor* owner, const Actor* target) const {
    Intent intent;
    intent.type = Intent::Type::Attack;
    intent.value = TextFormat("%i", get_actual_damage(owner, target, m_damage));
    return intent;
}

std::string AttackAction::get_description(const Actor* owner, const Actor* target) const {
    return TextFormat(
        "This enemy will attack you for %i damage",
        get_actual_damage(owner, target, m_damage)
    );
}

void AttackAction::build(SequenceEffect* sequence, Actor* owner, Actor* target) const {
    const float damage = m_damage;

    build_attack(
        sequence,
        owner,
        target,
        [=](SequenceEffect* sequence, Actor* owner, Actor* target) {
            sequence->add(new CallbackEffect([=]() {
                target->take_damage(owner->calculate_damage_dealt(damage));
            }));
        }
    );
}

// ============================================================================
// MultiAttackAction
// ============================================================================

Intent MultiAttackAction::get_intent(const Actor* owner, const Actor* target) const {
    Intent intent;
    intent.type = Intent::Type::Attack;
    intent.value = TextFormat(
        "%ix%i",
        get_actual_damage(owner, target, m_damage),
        static_cast<int32_t>(m_attacks)
    );
    return intent;
}

std::string MultiAttackAction::get_description(const Actor* owner, const Actor* target) const {
    return TextFormat(
        "This enemy will attack you %i times for %i damage each",
        static_cast<int32_t>(m_attacks),
        get_actual_damage(owner, target, m_damage)
    );
}

void MultiAttackAction::build(SequenceEffect* sequence, Actor* owner, Actor* target) const {
    const float damage = m_damage;

    build_attack(
        sequence,
        owner,
        target,
        [=](SequenceEffect* sequence, Actor* owner, Actor* target) {
            for (uint32_t i = 0; i < m_attacks; ++i) {
                sequence
                    ->add(new CallbackEffect([owner, target, damage]() {
                        target->take_damage(owner->calculate_damage_dealt(damage));
                    }))
                    ->add(new WaitEffect(0.25f));
            }
        }
    );
}

// ============================================================================
// DefendAction
// ============================================================================

Intent DefendAction::get_intent(const Actor*, const Actor*) const {
    Intent intent;
    intent.type = Intent::Type::Defend;
    return intent;
}

std::string DefendAction::get_description(const Actor*, const Actor*) const {
    return "This enemy will defend itself";
}

void DefendAction::build(SequenceEffect* sequence, Actor* owner, Actor*) const {
    const float defense = m_defense;

    sequence->add(
                new CallbackEffect([owner, defense]() { owner->gain_defense(defense); })
    )->add(new WaitEffect(0.5f));
}

// ============================================================================
// StrengthAction
// ============================================================================

Intent StrengthAction::get_intent(const Actor* owner, const Actor* target) const {
    Intent intent;
    intent.type = Intent::Type::Buff;
    return intent;
}

std::string StrengthAction::get_description(const Actor* owner, const Actor* target) const {
    return "This enemy will buff itself";
}

void StrengthAction::build(SequenceEffect* sequence, Actor* owner, Actor* target) const {
    const int32_t strength = m_strength;
    const float defense = m_defense;

    sequence->add(new CallbackEffect([owner, strength]() {
        owner->add_status_effect(new Strength(strength));
    }));

    if (defense > 0.0f) {
        sequence->add(new WaitEffect(0.35f))->add(new CallbackEffect([owner, defense]() {
            owner->gain_defense(defense);
        }));
    }

    sequence->add(new WaitEffect(0.5f));
}

// ============================================================================
// VulnAction
// ============================================================================

Intent VulnAction::get_intent(const Actor* owner, const Actor* target) const {
    Intent intent;
    intent.type = Intent::Type::Debuff;
    intent.value =
        (m_damage > 0.0f) ? TextFormat("%i", get_actual_damage(owner, target, m_damage)) : "";
    return intent;
}

std::string VulnAction::get_description(const Actor* owner, const Actor* target) const {
    return (m_damage > 0.0f) ? TextFormat(
                                   "This enemy will apply a debuff and attack you for %i damage",
                                   get_actual_damage(owner, target, m_damage)
                               )
                             : "This enemy will apply a debuff";
}

void VulnAction::build(SequenceEffect* sequence, Actor* owner, Actor* target) const {
    const uint32_t turns = m_turns;
    const float damage = m_damage;

    if (damage > 0.0f) {
        build_attack(
            sequence,
            owner,
            target,
            [=](SequenceEffect* sequence, Actor* owner, Actor* target) {
                sequence->add(new CallbackEffect([=]() {
                    target->take_damage(owner->calculate_damage_dealt(damage));
                    target->add_status_effect(new Vulnerable(turns));
                }));
            }
        );
    } else {
        sequence->add(new CallbackEffect([=]() {
            target->add_status_effect(new Vulnerable(turns));
        }));
    }

    sequence->add(new WaitEffect(0.25f));
}

// ============================================================================
// WeakAction
// ============================================================================

Intent WeakAction::get_intent(const Actor* owner, const Actor* target) const {
    Intent intent;
    intent.type = Intent::Type::Debuff;
    intent.value =
        (m_damage > 0.0f) ? TextFormat("%i", get_actual_damage(owner, target, m_damage)) : "";
    return intent;
}

std::string WeakAction::get_description(const Actor* owner, const Actor* target) const {
    return (m_damage > 0.0f) ? TextFormat(
                                   "This enemy will apply a debuff and attack you for %i damage",
                                   get_actual_damage(owner, target, m_damage)
                               )
                             : "This enemy will apply a debuff";
}

void WeakAction::build(SequenceEffect* sequence, Actor* owner, Actor* target) const {
    const uint32_t turns = m_turns;
    const float damage = m_damage;

    if (damage > 0.0f) {
        build_attack(
            sequence,
            owner,
            target,
            [=](SequenceEffect* sequence, Actor* owner, Actor* target) {
                sequence->add(new CallbackEffect([=]() {
                    target->take_damage(owner->calculate_damage_dealt(damage));
                    target->add_status_effect(new Weak(turns));
                }));
            }
        );
    } else {
        sequence->add(new CallbackEffect([=]() { target->add_status_effect(new Weak(turns)); }));
    }

    sequence->add(new WaitEffect(0.25f));
}