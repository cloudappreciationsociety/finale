#pragma once

#include "actor.h"

struct Intent {
    enum class Type { None, Attack, Defend, Buff, Debuff };

    Type type = Type::None;
    float value = 0.0f;

    void render(const Vector2& position, const Vector2& size) const;
};

class Enemy: public Actor {
public:
    enum class Type { None, Skeleton };

public:
    Actor* m_target = nullptr;
    Intent m_intent;

    uint32_t m_cycle_index = 0;
    uint32_t m_cycle_size = 0;

protected:
    void perform_intent();

    void advance_cycle() {
        m_cycle_index = (m_cycle_index + 1) % m_cycle_size;
    }

public:
    static Enemy* from_type(Enemy::Type type);

    using Actor::Actor;

    virtual void choose_intent() = 0; // Sets m_intent for the next turn
    virtual void take_turn();

    void render_ui() const override;
};

class Skeleton: public Enemy {
public:
    Skeleton();

    void choose_intent() override;
};