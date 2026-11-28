#include "effects/overlay_effects.h"

#include "constants.h"
#include "effects/easing.h"
#include "ui/ui.h"

namespace effects {

FadeIn::FadeIn(float duration) : Effect(duration, true, Layer::Overlay) {}

void FadeIn::render() const {
    float alpha = easing::in_quad(this->get_progress());

    ui::rectangle(constants::SCREEN_CENTER, constants::SCREEN_SIZE, Fade(BLACK, 1.0f - alpha));
}

FadeOut::FadeOut(float duration) : Effect(duration, true, Layer::Overlay) {}

void FadeOut::render() const {
    float alpha = easing::out_quad(this->get_progress());

    ui::rectangle(constants::SCREEN_CENTER, constants::SCREEN_SIZE, Fade(BLACK, alpha));
}

Banner::Banner(const std::string& text, float duration, bool blocks) :
    Effect(duration, blocks, Layer::Overlay),
    m_text(text) {}

void Banner::render() const {
    float t = this->get_progress();

    // Fade in over the first fifth, hold, fade out over the last fifth
    float alpha = 1.0f;
    if (t < 0.2f) {
        alpha = t / 0.2f;
    } else if (t > 0.8f) {
        alpha = (1.0f - t) / 0.2f;
    }

    ui::rectangle(
        constants::SCREEN_CENTER,
        {constants::SCREEN_WIDTH, constants::SCREEN_HEIGHT * 0.18f},
        Fade(BLACK, 0.6f * alpha)
    );

    ui::text_outlined(
        "main",
        m_text.c_str(),
        constants::SCREEN_CENTER,
        72,
        Fade(WHITE, alpha),
        3.0f,
        Fade(BLACK, alpha),
        ui::Anchor::Center
    );
}

} // namespace effects