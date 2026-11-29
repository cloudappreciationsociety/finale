#pragma once

#include <cstddef>
#include <memory>
#include <vector>

#include "action.h"
#include "actor.h"

class Enemy: public Actor {
public:
    enum class Type { None, Skeleton, DemonHead, Mushroom, Bomb, GiantSkeleton };

public:
    Actor* m_target = nullptr;
    std::vector<std::unique_ptr<Action>> m_actions;
    size_t m_cycle_index = 0; // The action performed next

protected:
    template<typename T>
    T* add_action(T* action) {
        m_actions.push_back(std::unique_ptr<Action>(action));
        return action;
    }

public:
    static Enemy* from_type(Enemy::Type type);

    using Actor::Actor;

    const Action* get_current_action() const;
    Intent get_intent() const;
    virtual void take_turn();
    void render_ui() const override;
};

class Skeleton: public Enemy {
public:
    Skeleton();
};

class GiantSkeleton: public Enemy {
public:
    GiantSkeleton();
};

class Bomb: public Enemy {
public:
    Bomb();
};