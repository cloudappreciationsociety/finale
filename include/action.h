#pragma once

#include <string>

#include "raylib.h"

class Actor;
class SequenceEffect;

struct Intent {
    enum class Type { None, Attack, Defend, Buff, Debuff };

    Type type = Type::None;
    float value = 0.0f;

    void render(const Vector2& position, const Vector2& size) const;

    std::string get_description() const;
};

// One thing an actor can do on its turn
// An enemy owns a list of them and cycles through the list, one per turn
class Action {
public:
    virtual ~Action() {}

    virtual Intent get_intent() const = 0;
    virtual std::string get_description() const = 0;

    void perform(Actor* owner, Actor* target) const;

protected:
    virtual void build(SequenceEffect* sequence, Actor* owner, Actor* target) const = 0;
};

class AttackAction: public Action {
public:
    explicit AttackAction(float damage) : m_damage(damage) {}

    Intent get_intent() const override;
    std::string get_description() const override;

protected:
    void build(SequenceEffect* sequence, Actor* owner, Actor* target) const override;

private:
    float m_damage;
};

class DefendAction: public Action {
public:
    explicit DefendAction(float defense) : m_defense(defense) {}

    Intent get_intent() const override;
    std::string get_description() const override;

protected:
    void build(SequenceEffect* sequence, Actor* owner, Actor* target) const override;

private:
    float m_defense;
};