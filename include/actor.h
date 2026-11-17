#pragma once

#include "entity.h"

class Actor: public Entity {
public:
    float m_health;
    float m_max_health;

public:
    using Entity::Entity;

    bool is_alive() const {
        return m_health > 0.0f;
    }

    virtual void take_damage(float damage) {
        m_health = std::max(0.0f, m_health - damage);
    }
};