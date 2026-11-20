#pragma once

#include "actor.h"

class Intent {
public:
    enum class Type { Attack, Defend, Buff, Debuff };
};

class Enemy: public Actor {
public:
    enum class Type { None, Skeleton };

public:
    Actor* m_target = nullptr;
    Intent m_intent;

public:
    static Enemy* from_type(Enemy::Type type);

    using Actor::Actor;

    void render_ui() const override;

    virtual void take_turn() = 0;
};

class Skeleton: public Enemy {
public:
    Skeleton();

    void take_turn() override;
};