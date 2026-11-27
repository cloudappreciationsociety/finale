#pragma once

#include <deque>
#include <memory>
#include <vector>

#include "effects/base_effects.h"

class EffectPlayer {
private:
    std::vector<std::unique_ptr<Effect>> m_playing;
    std::deque<std::unique_ptr<Effect>> m_queue; // Only the front is playing

    float m_time_scale = 1.0f;
    bool m_is_updating = false;
    bool m_should_clear = false;

private:
    EffectPlayer() = default;
    ~EffectPlayer() = default;

    void start(std::unique_ptr<Effect> effect);
    void queue(std::unique_ptr<Effect> effect);

public:
    static EffectPlayer& get() {
        static EffectPlayer instance;
        return instance;
    }

    template<typename T>
    T* play(T* effect) {
        this->start(std::unique_ptr<Effect>(effect));
        return effect;
    }

    template<typename T>
    T* enqueue(T* effect) {
        this->queue(std::unique_ptr<Effect>(effect));
        return effect;
    }

    // True while a blocking effect is playing or still waiting in the queue
    bool is_blocking() const;

    // True while any effect is playing or waiting
    bool is_playing() const;

    // Drops every effect without finishing it
    void clear();

    void update(float delta_time);
    void render(Effect::Layer layer) const;

    void set_time_scale(float time_scale) {
        m_time_scale = time_scale;
    }
};