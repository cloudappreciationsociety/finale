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
// Weak
// ============================================================================

Weak::Weak(int32_t turns) : StatusEffect("weak", turns) {}

StatusEffectTooltipData Weak::get_tooltip_data() const {
    return {"Weak", "Deal 25% less damage", "i_weak"};
}

float Weak::modify_damage_dealt(float damage) const {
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

void Exploding::on_expired(SequenceEffect& sequence) {
    Actor* owner_ptr = m_owner;
    if (!owner_ptr) {
        return;
    }

    CombatContext* context = owner_ptr->m_combat_context;
    if (!context) {
        return;
    }

    Actor* player = context->player;
    const float damage = static_cast<float>(m_damage);

    sequence
        .add(new CallbackEffect([player, owner_ptr, damage]() {
            Audio::get().play_sound("explosion");
            player->take_damage(damage);
            owner_ptr->take_damage(damage);
        }))
        ->add(new WaitEffect(0.5f));
}

// ============================================================================
// DemonMask
// ============================================================================

DemonMask::DemonMask(int32_t strength) :
    StatusEffect("demon_mask"),
    m_strength_per_turn(strength) {}

StatusEffectTooltipData DemonMask::get_tooltip_data() const {
    return {
        "Demon Mask",
        TextFormat("At the start of your turn, gain %i strength", m_strength_per_turn),
        "ca_demon_mask"
    };
}

int32_t DemonMask::get_display_number() const {
    return m_strength_per_turn;
}

void DemonMask::stack(const StatusEffect& other) {
    m_strength_per_turn += static_cast<const DemonMask&>(other).m_strength_per_turn;
}

void DemonMask::on_start_of_turn(SequenceEffect& sequence) {
    Actor* owner_ptr = m_owner;
    if (!owner_ptr) {
        return;
    }

    const float strength = static_cast<float>(m_strength_per_turn);

    sequence
        .add(new CallbackEffect([owner_ptr, strength]() {
            Audio::get().play_sound("demon_mask");
            owner_ptr->add_status_effect(new Strength(strength));
        }))
        ->add(new WaitEffect(0.35f));
}

// ============================================================================
// WallOfFire
// ============================================================================

WallOfFire::WallOfFire(float damage) : StatusEffect("wall_of_fire"), m_damage_per_turn(damage) {}

float WallOfFire::get_effective_damage() const {
    return m_owner ? m_owner->calculate_damage_dealt(m_damage_per_turn) : m_damage_per_turn;
}

int32_t WallOfFire::get_display_number() const {
    return static_cast<int32_t>(this->get_effective_damage());
}

StatusEffectTooltipData WallOfFire::get_tooltip_data() const {
    return {
        "Wall of Fire",
        TextFormat(
            "At the end of your turn, deal %i damage to all enemies",
            static_cast<int32_t>(this->get_effective_damage())
        ),
        "ca_wall_of_fire"
    };
}

void WallOfFire::stack(const StatusEffect& other) {
    m_damage_per_turn += static_cast<const WallOfFire&>(other).m_damage_per_turn;
}

void WallOfFire::on_end_of_turn(SequenceEffect& sequence) {
    Actor* owner_ptr = m_owner;
    if (!owner_ptr) {
        return;
    }

    const float damage = static_cast<float>(m_damage_per_turn);

    sequence
        .add(new CallbackEffect([owner_ptr, damage]() {
            Audio::get().play_sound("explosion");

            for (auto enemy : *(owner_ptr->m_combat_context->enemies)) {
                enemy->take_damage(owner_ptr->calculate_damage_dealt(damage));
            }
        }))
        ->add(new WaitEffect(0.35f));
}