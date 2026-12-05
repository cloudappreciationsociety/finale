#pragma once

#include <nlohmann/json.hpp>

#include <cstdint>
#include <memory>
#include <string>
#include <vector>

#include "raylib.h"

class Actor;
class SequenceEffect;

struct Intent {
    enum class Type { None, Unknown, Attack, Defend, Buff, Debuff };

    Type type = Type::Unknown;
    std::string value;

    void render(const Vector2& position, const Vector2& size) const;

    std::string get_tooltip_header() const;
};

struct ActionStep {
    enum class Type { Attack, Defend, Apply };
    enum class Target { Self, Target };

    Type type = Type::Attack;

    float amount = 0.0f; // Attack: damage per hit; Defend: defense gained
    uint32_t hits = 1; // Attack only

    std::vector<nlohmann::json> effects;
    Target target = Target::Target; // Apply only
};

class Action {
private:
    std::vector<ActionStep> m_steps;
    Intent::Type m_intent_type = Intent::Type::Unknown;

public:
    static std::shared_ptr<const Action> from_json(const nlohmann::json& data);

    Intent get_intent(const Actor* owner, const Actor* target) const;
    std::string get_description(const Actor* owner, const Actor* target) const;

    void perform(Actor* owner, Actor* target) const;

private:
    const ActionStep* get_first_attack() const;
    Intent::Type infer_intent_type() const;
};
