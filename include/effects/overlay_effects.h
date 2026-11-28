#pragma once

#include <string>

#include "effects/base_effects.h"
#include "raylib.h"

namespace effects {

class FadeIn: public Effect {
public:
    FadeIn(float duration = 1.0f);

    void render() const override;
};

class FadeOut: public Effect {
public:
    FadeOut(float duration = 1.0f);

    void render() const override;
};

class Banner: public Effect {
public:
    std::string m_text;

public:
    explicit Banner(const std::string& text, float duration = 1.2f, bool blocks = true);

    void render() const override;
};

} // namespace effects