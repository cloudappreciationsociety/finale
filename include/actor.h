#pragma once

#include "entity.h"

class Actor: public Entity {
public:
    std::string m_display_name;
    float m_health;
    float m_max_health;

    float m_defense = 0.0f;

private:
    void play_take_damage_effect(float damage);
    void play_death_effect();

public:
    using Entity::Entity;

    void update(float delta_time) override;
    void render() const override;
    virtual void render_ui() const;

    void gain_defense(float amount);
    void heal(float amount);
    virtual void take_damage(float damage);

    virtual void on_start_of_turn();
    virtual void on_end_of_turn();

    bool is_hovering(Vector2 point) const;

    bool is_alive() const {
        return m_health > 0.0f;
    }

    void reset_health(float health) {
        if (health > 0.0f) {
            m_status = Entity::Status::Active;
        }

        m_max_health = m_health = health;
    }
};