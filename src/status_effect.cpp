#include "status_effect.h"

#include <stdexcept>

#include "actor.h"
#include "audio.h"
#include "effects/effect_player.h"
#include "raylib.h"
#include "scenes/combat_scene.h"

using json = nlohmann::json;

namespace {

class Vulnerable: public StatusEffect {
public:
    Vulnerable(int32_t amount, const json&) :
        StatusEffect("vulnerable", "Vulnerable", "i_intent_none", Kind::Duration, amount) {}

    std::string get_description() const override {
        return TextFormat(
            "Take 50%% more damage from attacks for %i %s",
            m_amount,
            (m_amount == 1) ? "turn" : "turns"
        );
    }
};

class Weak: public StatusEffect {
public:
    Weak(int32_t amount, const json&) :
        StatusEffect("weak", "Weak", "i_weak", Kind::Duration, amount) {}

    std::string get_description() const override {
        return TextFormat(
            "Deal 25%% less damage for %i %s",
            m_amount,
            (m_amount == 1) ? "turn" : "turns"
        );
    }
};

class Strength: public StatusEffect {
public:
    Strength(int32_t amount, const json&) :
        StatusEffect("strength", "Strength", "i_intent_attack", Kind::Intensity, amount) {}

    std::string get_description() const override {
        if (m_amount > 0) {
            return TextFormat("Deal %i more damage", m_amount);
        } else {
            return TextFormat("Deal %i less damage", std::abs(m_amount));
        }
    }
};

class Exploding: public StatusEffect {
private:
    int32_t m_damage;

public:
    Exploding(int32_t amount, const json& params) :
        StatusEffect("exploding", "Exploding", "i_exploding", Kind::Duration, amount),
        m_damage(params.at("damage").get<int32_t>()) {}

    std::string get_description() const override {
        return TextFormat(
            "Explodes in %i %s, dealing %i damage to you and itself",
            m_amount,
            (m_amount == 1) ? "turn" : "turns",
            m_damage
        );
    }

    void on_expired(SequenceEffect& sequence) override {
        Actor* owner = m_owner;
        if (owner == nullptr || owner->m_combat_context == nullptr) {
            return;
        }

        Actor* player = owner->m_combat_context->player;
        const float damage = static_cast<float>(m_damage);

        sequence
            .add(new CallbackEffect([player, owner, damage]() {
                Audio::get().play_sound("explosion");
                player->take_damage(damage);
                owner->take_damage(damage);
            }))
            ->add(new WaitEffect(0.5f));
    }
};

class DemonMask: public StatusEffect {
public:
    DemonMask(int32_t amount, const json&) :
        StatusEffect("demon_mask", "Demon Mask", "ca_demon_mask", Kind::Intensity, amount) {}

    std::string get_description() const override {
        return TextFormat("At the start of your turn, gain %i strength", m_amount);
    }

    void on_start_of_turn(SequenceEffect& sequence) override {
        Actor* owner = m_owner;
        if (owner == nullptr) {
            return;
        }

        const int32_t strength = m_amount;

        sequence
            .add(new CallbackEffect([owner, strength]() {
                Audio::get().play_sound("demon_mask");
                owner->add_status_effect(StatusEffect::create("strength", strength));
            }))
            ->add(new WaitEffect(0.35f));
    }
};

class WallOfFire: public StatusEffect {
public:
    WallOfFire(int32_t amount, const json&) :
        StatusEffect("wall_of_fire", "Wall of Fire", "ca_wall_of_fire", Kind::Intensity, amount) {}

    float get_effective_damage() const {
        const float base = static_cast<float>(m_amount);
        return m_owner ? m_owner->calculate_damage_dealt(base) : base;
    }

    std::string get_description() const override {
        return TextFormat(
            "At the end of your turn, deal %i damage to all enemies",
            static_cast<int32_t>(this->get_effective_damage())
        );
    }

    int32_t get_display_number() const override {
        return static_cast<int32_t>(this->get_effective_damage());
    }

    void on_end_of_turn(SequenceEffect& sequence) override {
        Actor* owner = m_owner;
        if (owner == nullptr || owner->m_combat_context == nullptr) {
            return;
        }

        const float damage = static_cast<float>(m_amount);

        sequence
            .add(new CallbackEffect([owner, damage]() {
                Audio::get().play_sound("explosion");

                for (auto enemy : *(owner->m_combat_context->enemies)) {
                    enemy->take_damage(owner->calculate_damage_dealt(damage));
                }
            }))
            ->add(new WaitEffect(0.35f));
    }
};

class ManaWell: public StatusEffect {
private:
    uint32_t m_mana_gain = 1;

public:
    ManaWell(int32_t amount, const json&) :
        StatusEffect("mana_well", "Mana Well", "ca_mana_well", Kind::Intensity, amount) {}

    std::string get_description() const override {
        return TextFormat(
            "At the start of your turn, gain %i mana and upgrade this by %i",
            m_mana_gain,
            m_amount
        );
    }

    void on_start_of_turn(SequenceEffect& sequence) override {
        Player* owner = dynamic_cast<Player*>(m_owner);
        if (owner == nullptr) {
            return;
        }

        const uint32_t mana_gain = m_mana_gain;

        sequence.add(
                    new CallbackEffect([owner, mana_gain]() { owner->m_mana += mana_gain; })
        )->add(new WaitEffect(0.35f));

        m_mana_gain += m_amount;
    }
};

class FrostArmor: public StatusEffect {
public:
    FrostArmor(int32_t amount, const json&) :
        StatusEffect("frost_armor", "Frost Armor", "ca_frost_armor", Kind::Intensity, amount) {}

    std::string get_description() const override {
        return TextFormat(
            "At the end of your turn, gain %i defense",
            static_cast<int32_t>(m_amount)
        );
    }

    void on_end_of_turn(SequenceEffect& sequence) override {
        Actor* owner = m_owner;
        if (owner == nullptr || owner->m_combat_context == nullptr) {
            return;
        }

        const float defense = static_cast<float>(m_amount);

        sequence.add(
                    new CallbackEffect([owner, defense]() { owner->gain_defense(defense); })
        )->add(new WaitEffect(0.35f));
    }
};

class Crystallize: public StatusEffect {
public:
    Crystallize(int32_t amount, const json&) :
        StatusEffect("crystallize", "Crystallize", "ca_crystallize", Kind::Intensity, amount) {}

    std::string get_description() const override {
        return TextFormat("Defense is no longer removed at start of turn");
    }
};

class Dexterity: public StatusEffect {
public:
    Dexterity(int32_t amount, const json&) :
        StatusEffect("dexterity", "Dexterity", "i_defense", Kind::Intensity, amount) {}

    std::string get_description() const override {
        if (m_amount > 0) {
            return TextFormat("Increases defense gained by %i", m_amount);
        } else {
            return TextFormat("Reduces defense gained by %i", std::abs(m_amount));
        }
    }
};

class Frail: public StatusEffect {
public:
    Frail(int32_t amount, const json&) :
        StatusEffect("frail", "Frail", "i_frail", Kind::Duration, amount) {}

    std::string get_description() const override {
        return TextFormat(
            "Defense gained is reduced by 25%% for %i %s",
            m_amount,
            (m_amount == 1) ? "turn" : "turns"
        );
    }
};

struct StatusEffectEntry {
    const char* id;
    StatusEffect* (*constructor)(int32_t amount, const json& params);
};

template<typename T>
StatusEffect* construct_status_effect(int32_t amount, const json& params) {
    return new T(amount, params);
}

const StatusEffectEntry STATUS_EFFECT_TABLE[] = {
    {"vulnerable", &construct_status_effect<Vulnerable>},
    {"weak", &construct_status_effect<Weak>},
    {"strength", &construct_status_effect<Strength>},
    {"exploding", &construct_status_effect<Exploding>},
    {"demon_mask", &construct_status_effect<DemonMask>},
    {"wall_of_fire", &construct_status_effect<WallOfFire>},
    {"mana_well", &construct_status_effect<ManaWell>},
    {"frost_armor", &construct_status_effect<FrostArmor>},
    {"crystallize", &construct_status_effect<Crystallize>},
    {"dexterity", &construct_status_effect<Dexterity>},
    {"frail", &construct_status_effect<Frail>}
};

constexpr size_t STATUS_EFFECT_COUNT = sizeof(STATUS_EFFECT_TABLE) / sizeof(STATUS_EFFECT_TABLE[0]);

const StatusEffectEntry* find_entry(const std::string& id) {
    for (size_t i = 0; i < STATUS_EFFECT_COUNT; ++i) {
        if (id == STATUS_EFFECT_TABLE[i].id) {
            return &STATUS_EFFECT_TABLE[i];
        }
    }
    return nullptr;
}

} // namespace

// ============================================================================
// StatusEffect
// ============================================================================

StatusEffect* StatusEffect::create(const std::string& id, int32_t amount, const json& params) {
    const StatusEffectEntry* entry = find_entry(id);
    return entry ? entry->constructor(amount, params) : nullptr;
}

StatusEffect* StatusEffect::from_json(const json& spec) {
    const std::string id = spec.at("effect").get<std::string>();

    const StatusEffectEntry* entry = find_entry(id);
    if (entry == nullptr) {
        throw std::runtime_error("Unknown status effect '" + id + "'");
    }

    return entry->constructor(spec.value("amount", 1), spec);
}

bool StatusEffect::exists(const std::string& id) {
    return find_entry(id) != nullptr;
}

std::vector<std::string> StatusEffect::all_ids() {
    std::vector<std::string> ids;
    for (size_t i = 0; i < STATUS_EFFECT_COUNT; ++i) {
        ids.push_back(STATUS_EFFECT_TABLE[i].id);
    }
    return ids;
}

void StatusEffect::tick() {
    if (m_kind == Kind::Duration && m_amount > 0) {
        --m_amount;
    }
}

bool StatusEffect::is_expired() const {
    return (m_kind == Kind::Duration) ? (m_amount <= 0) : (m_amount == 0);
}