#pragma once

#include <cstddef>
#include <memory>
#include <vector>

#include "action.h"
#include "actor.h"

class Enemy: public Actor {
public:
    enum class Type {
        None,
        Skeleton,
        DemonHead,
        Mushroom,
        Bomb,
        AngrySkeleton,
        GiantSkeleton,
        BossSkeleton
    };

public:
    Actor* m_target = nullptr;
    std::vector<std::unique_ptr<Action>> m_actions;
    size_t m_cycle_index = 0; // The action performed next
    bool m_completed_turn = false;

private:
    std::vector<ui::Tooltip> get_tooltips() const;

protected:
    template<typename T>
    T* add_action(T* action) {
        m_actions.push_back(std::unique_ptr<Action>(action));
        return action;
    }

public:
    static Enemy* from_type(Enemy::Type type);

    using Actor::Actor;

    void on_end_of_turn() override;
    const Action* get_current_action() const;
    Intent get_intent() const;
    virtual void take_turn();
    void render_ui() const override;
};

class Skeleton: public Enemy {
public:
    Skeleton();
};

class AngrySkeleton: public Enemy {
public:
    AngrySkeleton();
};

class GiantSkeleton: public Enemy {
public:
    GiantSkeleton();
};

class BossSkeleton: public Enemy {
public:
    BossSkeleton();
};

class Bomb: public Enemy {
public:
    Bomb();
};

class Mushroom: public Enemy {
public:
    Mushroom();
};