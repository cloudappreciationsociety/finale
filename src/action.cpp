#include "action.h"

#include <unordered_map>

#include "actor.h"
#include "constants.h"
#include "effects/actor_effects.h"
#include "effects/effect_player.h"
#include "ui/icon.h"
#include "ui/ui.h"

// ============================================================================
// Intent
// ============================================================================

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

// ============================================================================
// AttackAction
// ============================================================================

Intent AttackAction::get_intent() const {
    Intent intent;
    intent.type = Intent::Type::Attack;
    intent.value = m_damage;
    return intent;
}

std::string AttackAction::get_description() const {
    return std::string("This enemy will attack you for ")
        + std::to_string(static_cast<int>(m_damage)) + " damage.";
}

void AttackAction::build(SequenceEffect* sequence, Actor* owner, Actor* target) const {
    static constexpr float MOVE_TO_SECONDS = 0.35f;
    static constexpr float MOVE_BACK_SECONDS = 0.45f;

    if (target == nullptr) {
        return;
    }

    const float damage = m_damage;

    auto translate_to = new effects::Translate(owner, constants::SCREEN_CENTER, MOVE_TO_SECONDS);
    translate_to->m_easing_fn = easing::in_quad;

    auto translate_back = new effects::Translate(owner, owner->m_position, MOVE_BACK_SECONDS);
    translate_back->m_easing_fn = easing::out_quad;

    sequence->add(translate_to)
        ->add(new CallbackEffect([target, damage]() { target->take_damage(damage); }))
        ->add(translate_back);
}

// ============================================================================
// DefendAction
// ============================================================================

Intent DefendAction::get_intent() const {
    Intent intent;
    intent.type = Intent::Type::Defend;
    intent.value = m_defense;
    return intent;
}

std::string DefendAction::get_description() const {
    return "This enemy will defend itself";
}

void DefendAction::build(SequenceEffect* sequence, Actor* owner, Actor*) const {
    const float defense = m_defense;

    sequence->add(
                new CallbackEffect([owner, defense]() { owner->gain_defense(defense); })
    )->add(new WaitEffect(0.5f));
}