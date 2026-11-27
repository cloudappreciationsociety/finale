#include "effects/overlay_effects.h"

#include "constants.h"
#include "ui/ui.h"

namespace effects {

Banner::Banner(const std::string& text, float duration, bool blocks) :
    Effect(duration, blocks, Layer::Overlay),
    m_text(text) {}

void Banner::render() const {
    const float t = this->get_progress();

    // Fade in over the first fifth, hold, fade out over the last fifth
    float alpha = 1.0f;
    if (t < 0.2f) {
        alpha = t / 0.2f;
    } else if (t > 0.8f) {
        alpha = (1.0f - t) / 0.2f;
    }

    const float band_height = constants::SCREEN_SIZE.y * 0.18f;

    DrawRectangle(
        0,
        static_cast<int>(constants::SCREEN_CENTER.y - band_height / 2.0f),
        static_cast<int>(constants::SCREEN_SIZE.x),
        static_cast<int>(band_height),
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