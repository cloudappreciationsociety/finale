#include "status_effect.h"

#include <algorithm>
#include <cmath>

#include "actor.h"
#include "audio.h"
#include "effects/effect_player.h"
#include "raylib.h"
#include "scenes/combat_scene.h"

// ============================================================================
// StatusEffect
// ============================================================================

StatusEffect::StatusEffect(std::string type, int32_t turns_remaining) :
    m_type(type),
    m_turns_remaining(turns_remaining) {}

void StatusEffect::stack(const StatusEffect& other) {
    if (m_turns_remaining != INFINITE_TURNS && other.m_turns_remaining != INFINITE_TURNS) {
        m_turns_remaining += other.m_turns_remaining;
    } else {
        m_turns_remaining = INFINITE_TURNS;
    }
}

void StatusEffect::tick() {
    if (m_turns_remaining != INFINITE_TURNS && m_turns_remaining > 0) {
        --m_turns_remaining;
    }
}

bool StatusEffect::is_expired() const {
    return m_turns_remaining != INFINITE_TURNS && m_turns_remaining <= 0;
}

// ============================================================================
// Vulnerable
// ============================================================================

Vulnerable::Vulnerable(int32_t turns) : StatusEffect("vulnerable", turns) {}

StatusEffectTooltipData Vulnerable::get_tooltip_data() const {
    return {"Vulnerable", "Take 50% more damage from attacks", "i_intent_none"};
}

float Vulnerable::modify_damage_taken(float damage) const {
    return std::floor(damage * DAMAGE_MULTIPLIER);
}

// ============================================================================
// Strength
// ============================================================================

Strength::Strength(int32_t amount) : StatusEffect("strength"), m_amount(amount) {}

StatusEffectTooltipData Strength::get_tooltip_data() const {
    return {"Strength", TextFormat("Deal %i more damage", m_amount), "i_intent_attack"};
}

int32_t Strength::get_display_number() const {
    return m_amount;
}

void Strength::stack(const StatusEffect& other) {
    m_amount += static_cast<const Strength&>(other).m_amount;
}

float Strength::modify_damage_dealt(float damage) const {
    return std::max(0.0f, damage + static_cast<float>(m_amount));
}

bool Strength::is_expired() const {
    return m_amount == 0;
}

// ============================================================================
// Exploding
// ============================================================================

Exploding::Exploding(int32_t turns, int32_t damage) :
    StatusEffect("exploding", turns),
    m_damage(damage) {}

StatusEffectTooltipData Exploding::get_tooltip_data() const {
    return {
        "Exploding",
        TextFormat(
            "Explodes in %i %s, dealing %i damage to you and itself",
            m_turns_remaining,
            m_turns_remaining == 1 ? "turn" : "turns",
            m_damage
        ),
        "i_exploding"
    };
}

void Exploding::on_expired(Actor& owner, SequenceEffect& sequence) {
    CombatContext* context = owner.m_combat_context;
    if (!context) {
        return;
    }

    Actor* player = context->player;
    Actor* owner_ptr = &owner;
    const float damage = static_cast<float>(m_damage);

    sequence
        .add(new CallbackEffect([player, owner_ptr, damage]() {
            Audio::get().play_sound("explosion");
            player->take_damage(damage);
            owner_ptr->take_damage(damage);
        }))
        ->add(new WaitEffect(0.5f));
}