#pragma once

#include "actor.h"
#include "easing.h"
#include "effects/base_effects.h"
#include "raylib.h"

namespace effects {

// Damage numbers, status effects wearing off, etc.
class TextIndicator: public Effect {
public:
    std::string m_text;
    Vector2 m_origin;
    Color m_color = WHITE;
    int32_t m_font_size = 40;
    float m_rise = 100.0f; // How many pixels this goes up

public:
    TextIndicator(
        const std::string& text,
        Vector2 origin,
        Color color,
        float rise = 100.0f,
        float duration = 0.5f
    );

    void render() const override;
};

// Actors shake left and right upon taking damage
class Shake: public Effect {
public:
    Actor* m_actor;
    float m_damage;
    Vector2 m_original_position;

protected:
    void on_finish() override;

public:
    Shake(Actor* actor, float damage);

    void render() const override;
};

class Translate: public Effect {
public:
    Actor* m_actor;
    Vector2 m_original_position;
    Vector2 m_goal_position;
    EasingFunction m_easing_fn = nullptr;

protected:
    void on_start() override;
    void on_update(float delta_time) override;

public:
    Translate(Actor* actor, Vector2 m_goal_position, float duration = 0.35f);
};

class Flash: public Effect {
public:
    Actor* m_actor;
    Color m_color;
    Color m_original_color;

protected:
    void on_start() override;
    void on_update(float delta_time) override;
    void on_finish() override;

public:
    Flash(Actor* actor, Color color, float duration = 0.25f);
};

// Fades out the actor's texture
class Death: public Effect {
public:
    Actor* m_actor;
    unsigned char m_original_alpha;

protected:
    void on_start() override;
    void on_update(float delta_time) override;
    void on_finish() override;

public:
    Death(Actor* actor, bool blocks = false, float duration = 0.5f);
};

// Plays an animation on the actor
class Animate: public Effect {};

} // namespace effects
