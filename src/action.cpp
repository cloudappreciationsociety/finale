#include "action.h"

#include <stdexcept>
#include <unordered_map>

#include "actor.h"
#include "constants.h"
#include "effects/actor_effects.h"
#include "effects/effect_player.h"
#include "status_effect.h"
#include "ui/icon.h"
#include "ui/ui.h"

using json = nlohmann::json;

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
    static const std::unordered_map<Intent::Type, std::string> INTENT_ICONS = {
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
    switch (type) {
        case (Intent::Type::Attack):
            return "Intent: Attack";
        case (Intent::Type::Defend):
            return "Intent: Defend";
        case (Intent::Type::Buff):
            return "Intent: Buff";
        case (Intent::Type::Debuff):
            return "Intent: Debuff";
        default:
            return "Intent: Unknown";
    }
}

static ActionStep parse_step(const json& data) {
    static const std::unordered_map<std::string, ActionStep::Type> TYPES = {
        {"attack", ActionStep::Type::Attack},
        {"defend", ActionStep::Type::Defend},
        {"apply", ActionStep::Type::Apply},
    };

    const std::string type_name = data.at("type").get<std::string>();
    auto type_it = TYPES.find(type_name);
    if (type_it == TYPES.end()) {
        throw std::runtime_error("Unknown action step type '" + type_name + "'");
    }

    ActionStep step;
    step.type = type_it->second;

    switch (step.type) {
        case (ActionStep::Type::Attack): {
            step.amount = data.at("damage").get<float>();
            step.hits = data.value("hits", 1u);

            if (data.contains("apply")) {
                for (const json& status_effect : data.at("apply")) {
                    step.effects.push_back(status_effect);
                }
            }
            break;
        }

        case (ActionStep::Type::Defend): {
            step.amount = data.at("amount").get<float>();
            break;
        }

        case (ActionStep::Type::Apply): {
            step.effects.push_back(data);

            const std::string target = data.value("target", "target");
            if (target == "self") {
                step.target = ActionStep::Target::Self;
            } else {
                step.target = ActionStep::Target::Target;
            }
            break;
        }
    }

    return step;
}

std::shared_ptr<const Action> Action::from_json(const json& data) {
    static const std::unordered_map<std::string, Intent::Type> INTENTS = {
        {"attack", Intent::Type::Attack},
        {"defend", Intent::Type::Defend},
        {"buff", Intent::Type::Buff},
        {"debuff", Intent::Type::Debuff},
        {"unknown", Intent::Type::Unknown},
    };

    std::shared_ptr<Action> action(new Action);

    for (const json& step : data.at("steps")) {
        action->m_steps.push_back(parse_step(step));
    }

    if (data.contains("intent")) {
        const std::string intent = data.at("intent").get<std::string>();
        auto it = INTENTS.find(intent);
        if (it == INTENTS.end()) {
            throw std::runtime_error("Unknown intent '" + intent + "'");
        }
        action->m_intent_type = it->second;
    } else {
        action->m_intent_type = action->infer_intent_type();
    }

    return action;
}

// ============================================================================
// Action
// ============================================================================

const ActionStep* Action::get_first_attack() const {
    for (const ActionStep& step : m_steps) {
        if (step.type == ActionStep::Type::Attack) {
            return &step;
        }
    }
    return nullptr;
}

// Debuffing the player > attacking > buffing self > defending
Intent::Type Action::infer_intent_type() const {
    bool attacks = false;
    bool debuffs = false;
    bool buffs = false;
    bool defends = false;

    for (const ActionStep& step : m_steps) {
        switch (step.type) {
            case (ActionStep::Type::Attack): {
                attacks = true;
                debuffs = debuffs || !step.effects.empty();
                break;
            }
            case (ActionStep::Type::Defend): {
                defends = true;
                break;
            }
            case (ActionStep::Type::Apply): {
                if (step.target == ActionStep::Target::Self) {
                    buffs = true;
                } else {
                    debuffs = true;
                }
                break;
            }
        }
    }

    if (debuffs) {
        return Intent::Type::Debuff;
    }
    if (attacks) {
        return Intent::Type::Attack;
    }
    if (buffs) {
        return Intent::Type::Buff;
    }
    if (defends) {
        return Intent::Type::Defend;
    }
    return Intent::Type::Unknown;
}

Intent Action::get_intent(const Actor* owner, const Actor* target) const {
    Intent intent;
    intent.type = m_intent_type;

    // Any attack shows its damage, whatever the intent icon is
    if (const ActionStep* attack = this->get_first_attack()) {
        const int32_t damage = get_actual_damage(owner, target, attack->amount);

        intent.value = (attack->hits > 1)
            ? TextFormat("%ix%i", damage, static_cast<int32_t>(attack->hits))
            : TextFormat("%i", damage);
    }

    return intent;
}

std::string Action::get_description(const Actor* owner, const Actor* target) const {
    std::string attack_text;
    if (const ActionStep* attack = this->get_first_attack()) {
        const int32_t damage = get_actual_damage(owner, target, attack->amount);

        attack_text = (attack->hits > 1) ? TextFormat(
                                               "attack you %i times for %i damage each",
                                               static_cast<int32_t>(attack->hits),
                                               damage
                                           )
                                         : TextFormat("attack you for %i damage", damage);
    }

    switch (m_intent_type) {
        case (Intent::Type::Attack): {
            return "This enemy will " + attack_text;
        }

        case (Intent::Type::Debuff): {
            return attack_text.empty() ? "This enemy will apply a debuff"
                                       : "This enemy will apply a debuff and " + attack_text;
        }

        case (Intent::Type::Buff): {
            return "This enemy will buff itself";
        }

        case (Intent::Type::Defend): {
            return "This enemy will defend itself";
        }

        default:
            return "This enemy's intent is unknown";
    }
}

// Lunge to the middle of the screen, land each hit, apply on-hit effects, come back
static void
build_attack(SequenceEffect* sequence, Actor* owner, Actor* target, const ActionStep& step) {
    static constexpr float MOVE_TO_SECONDS = 0.35f;
    static constexpr float MOVE_BACK_SECONDS = 0.45f;
    static constexpr float BETWEEN_HITS_SECONDS = 0.25f;

    auto translate_to = new effects::Translate(owner, constants::SCREEN_CENTER, MOVE_TO_SECONDS);
    translate_to->m_easing_fn = easing::in_quad;

    auto translate_back = new effects::Translate(owner, owner->m_position, MOVE_BACK_SECONDS);
    translate_back->m_easing_fn = easing::out_quad;

    sequence->add(translate_to);

    const float damage = step.amount;
    for (uint32_t i = 0; i < step.hits; ++i) {
        sequence->add(new CallbackEffect([owner, target, damage]() {
            target->take_damage(owner->calculate_damage_dealt(damage));
        }));

        if (step.hits > 1) {
            sequence->add(new WaitEffect(BETWEEN_HITS_SECONDS));
        }
    }

    for (const json& status_effect_json : step.effects) {
        sequence->add(new CallbackEffect([target, status_effect_json]() {
            target->add_status_effect(StatusEffect::from_json(status_effect_json));
        }));
    }

    sequence->add(translate_back);
}

void Action::perform(Actor* owner, Actor* target) const {
    static constexpr float STEP_PAUSE_SECONDS = 0.35f;
    static constexpr float END_PAUSE_SECONDS = 0.25f;

    SequenceEffect* sequence = new SequenceEffect;
    sequence->m_blocks = true;

    for (const ActionStep& step : m_steps) {
        switch (step.type) {
            case (ActionStep::Type::Attack): {
                if (target != nullptr) {
                    build_attack(sequence, owner, target, step);
                }
                break;
            }

            case (ActionStep::Type::Defend): {
                const float defense = step.amount;
                sequence
                    ->add(new CallbackEffect([owner, defense]() { owner->gain_defense(defense); }))
                    ->add(new WaitEffect(STEP_PAUSE_SECONDS));
                break;
            }

            case (ActionStep::Type::Apply): {
                Actor* recipient = (step.target == ActionStep::Target::Self) ? owner : target;
                if (recipient == nullptr) {
                    break;
                }

                const json spec = step.effects.front();
                sequence
                    ->add(new CallbackEffect([recipient, spec]() {
                        recipient->add_status_effect(StatusEffect::from_json(spec));
                    }))
                    ->add(new WaitEffect(STEP_PAUSE_SECONDS));
                break;
            }
        }
    }

    sequence->add(new WaitEffect(END_PAUSE_SECONDS));

    EffectPlayer::get().enqueue(sequence);
}
