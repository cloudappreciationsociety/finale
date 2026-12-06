#include "effects/actor_effects.h"

#include <cmath>

#include "raymath.h"
#include "ui/ui.h"

namespace effects {

// ============================================================================
// TextIndicator
// ============================================================================

TextIndicator::TextIndicator(
    const std::string& text,
    Vector2 origin,
    Color color,
    float rise,
    float duration
) :
    Effect(duration, false, Effect::Layer::Overlay),
    m_text(text),
    m_origin(origin),
    m_color(color),
    m_rise(rise) {}

void TextIndicator::render() const {
    float t = this->get_progress();

    float dy = easing::out_quad(t) * m_rise;

    // Start fading linearly when over 60% progress
    static constexpr float FADE_BEGIN = 0.6f;
    float alpha = (t < FADE_BEGIN) ? 1.0f : 1.0f - ((t - FADE_BEGIN) / (1 - FADE_BEGIN));

    ui::text_outlined(
        "main",
        m_text.c_str(),
        {m_origin.x, m_origin.y - dy},
        m_font_size,
        Fade(m_color, alpha),
        1.5f,
        Fade(BLACK, alpha),
        ui::Anchor::Center
    );
}

// ============================================================================
// Shake
// ============================================================================

Shake::Shake(Actor* actor, float damage) :
    Effect(Clamp(damage * 0.05f, 0.25f, 0.5f), false, Effect::Layer::World),
    m_actor(actor),
    m_damage(damage),
    m_original_position(actor->m_position) {}

// Uses a damped sine wave
void Shake::render() const {
    float elapsed = this->get_elapsed();

    static constexpr float FREQUENCY = 5.0f;
    static constexpr float OMEGA = 2.0f * PI * FREQUENCY;
    static constexpr float DAMPING = 0.975f;

    float initial_amplitude = Clamp(m_damage * 2.0f, 25.0f, 75.0f);

    // Calculate decayed amplitude and current wave position
    float amplitude = initial_amplitude * std::exp(-DAMPING * elapsed);
    float dx = amplitude * std::sin(OMEGA * elapsed);

    m_actor->m_position.x = m_original_position.x + dx;
}

void Shake::on_finish() {
    m_actor->m_position = m_original_position;
}

// ============================================================================
// Translate
// ============================================================================

Translate::Translate(Actor* actor, Vector2 goal_position, float duration) :
    Effect(duration, false, Effect::Layer::World),
    m_actor(actor),
    m_goal_position(goal_position) {}

void Translate::on_start() {
    m_original_position = m_actor->m_position;
}

void Translate::on_update(float) {
    float t = this->get_progress();
    if (m_easing_fn) {
        t = m_easing_fn(t);
    }

    m_actor->m_position = Vector2Add(
        m_original_position,
        Vector2Scale(Vector2Subtract(m_goal_position, m_original_position), t)
    );
}

// ============================================================================
// Flash
// ============================================================================

Flash::Flash(Actor* actor, Color color, float duration) :
    Effect(duration, false, Layer::World),
    m_actor(actor),
    m_color(color) {}

void Flash::on_start() {
    m_original_color = m_actor->m_texture.m_tint;
    m_actor->m_texture.m_tint = m_color;
}

void Flash::on_update(float) {
    m_actor->m_texture.m_tint = ColorLerp(m_color, m_original_color, this->get_progress());
}

void Flash::on_finish() {
    m_actor->m_texture.m_tint = m_original_color;
}

// ============================================================================
// Death
// ============================================================================

Death::Death(Actor* actor, bool blocks, float duration) :
    Effect(duration, blocks, Layer::World),
    m_actor(actor) {}

void Death::on_start() {
    m_original_alpha = m_actor->m_texture.m_tint.a;
}

void Death::on_update(float) {
    m_actor->m_texture.m_tint.a =
        static_cast<unsigned char>(static_cast<float>(255 * (1.0f - this->get_progress())));
}

void Death::on_finish() {
    m_actor->m_status = Entity::Status::Inactive;
    m_actor->m_texture.m_tint.a = m_original_alpha;
}

} // namespace effects