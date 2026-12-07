#include "effects/effect_player.h"

#include <algorithm>

void EffectPlayer::start(std::unique_ptr<Effect> effect) {
    m_playing.push_back(std::move(effect));
}

void EffectPlayer::queue(std::unique_ptr<Effect> effect) {
    m_queue.push_back(std::move(effect));
}

bool EffectPlayer::is_blocking() const {
    for (const auto& effect : m_playing) {
        if (effect->is_blocking()) {
            return true;
        }
    }

    for (const auto& effect : m_queue) {
        if (effect->is_blocking()) {
            return true;
        }
    }

    return false;
}

bool EffectPlayer::is_playing() const {
    return !m_playing.empty() || !m_queue.empty();
}

void EffectPlayer::clear() {
    if (m_is_updating) {
        m_should_clear = true;
        return;
    }

    for (auto& effect : m_playing) {
        effect->on_finish();
    }

    for (auto& effect : m_queue) {
        effect->on_finish();
    }

    m_playing.clear();
    m_queue.clear();
}

void EffectPlayer::update(float delta_time) {
    float time = delta_time * m_time_scale;

    m_is_updating = true;

    // Play the effect at the front of the queue. If it finishes, start the next one immediately
    float queue_time = time;
    while (!m_queue.empty() && !m_should_clear) {
        Effect& current = *m_queue.front();
        current.update(queue_time);

        if (!current.is_finished()) {
            break;
        }

        m_queue.pop_front();
        queue_time = 0.0f;
    }

    for (size_t i = 0; i < m_playing.size() && !m_should_clear; ++i) {
        m_playing[i]->update(time);
    }

    m_playing.erase(
        std::remove_if(
            m_playing.begin(),
            m_playing.end(),
            [](const std::unique_ptr<Effect>& effect) { return effect->is_finished(); }
        ),
        m_playing.end()
    );

    m_is_updating = false;

    if (m_should_clear) {
        m_should_clear = false;
        m_playing.clear();
        m_queue.clear();
    }
}

void EffectPlayer::render(Effect::Layer layer) const {
    if (!m_queue.empty() && m_queue.front()->m_layer == layer) {
        m_queue.front()->render();
    }

    for (const auto& effect : m_playing) {
        if (effect->m_layer == layer) {
            effect->render();
        }
    }
}