#pragma once

#include <cstdint>
#include <string>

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

// One thing an actor can do on its turn
// An enemy owns a list of them and cycles through the list, one per turn
class Action {
public:
    virtual ~Action() {}

    virtual Intent get_intent(const Actor* owner, const Actor* target) const = 0;
    virtual std::string get_description(const Actor* owner, const Actor* target) const = 0;

    void perform(Actor* owner, Actor* target) const;

protected:
    virtual void build(SequenceEffect* sequence, Actor* owner, Actor* target) const = 0;
};

class AttackAction: public Action {
private:
    float m_damage;

public:
    explicit AttackAction(float damage) : m_damage(damage) {}

    Intent get_intent(const Actor* owner, const Actor* target) const override;
    std::string get_description(const Actor* owner, const Actor* target) const override;

protected:
    void build(SequenceEffect* sequence, Actor* owner, Actor* target) const override;
};

class MultiAttackAction: public Action {
private:
    float m_damage;
    uint32_t m_attacks;

public:
    explicit MultiAttackAction(float damage, uint32_t attacks) :
        m_damage(damage),
        m_attacks(attacks) {}

    Intent get_intent(const Actor* owner, const Actor* target) const override;
    std::string get_description(const Actor* owner, const Actor* target) const override;

protected:
    void build(SequenceEffect* sequence, Actor* owner, Actor* target) const override;
};

class DefendAction: public Action {
private:
    float m_defense;

public:
    explicit DefendAction(float defense) : m_defense(defense) {}

    Intent get_intent(const Actor* owner, const Actor* target) const override;
    std::string get_description(const Actor* owner, const Actor* target) const override;

protected:
    void build(SequenceEffect* sequence, Actor* owner, Actor* target) const override;
};

class StrengthAction: public Action {
private:
    int32_t m_strength;
    float m_defense;

public:
    explicit StrengthAction(int32_t strength, float defense = 0.0f) :
        m_strength(strength),
        m_defense(defense) {}

    Intent get_intent(const Actor* owner, const Actor* target) const override;
    std::string get_description(const Actor* owner, const Actor* target) const override;

protected:
    void build(SequenceEffect* sequence, Actor* owner, Actor* target) const override;
};

class VulnAction: public Action {
private:
    uint32_t m_turns;
    float m_damage;

public:
    explicit VulnAction(uint32_t turns, float damage = 0.0f) : m_turns(turns), m_damage(damage) {}

    Intent get_intent(const Actor* owner, const Actor* target) const override;
    std::string get_description(const Actor* owner, const Actor* target) const override;

protected:
    void build(SequenceEffect* sequence, Actor* owner, Actor* target) const override;
};

class WeakAction: public Action {
private:
    uint32_t m_turns;
    float m_damage;

public:
    explicit WeakAction(uint32_t turns, float damage = 0.0f) : m_turns(turns), m_damage(damage) {}

    Intent get_intent(const Actor* owner, const Actor* target) const override;
    std::string get_description(const Actor* owner, const Actor* target) const override;

protected:
    void build(SequenceEffect* sequence, Actor* owner, Actor* target) const override;
};