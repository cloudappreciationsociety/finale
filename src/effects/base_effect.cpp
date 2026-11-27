#include <algorithm>

#include "effects/base_effects.h"

Effect::Effect(float duration, bool blocks, Layer layer) :
    m_duration(duration),
    m_blocks(blocks),
    m_layer(layer) {}

void Effect::update(float delta_time) {
    if (m_is_finished) {
        return;
    }

    if (!m_is_started) {
        m_is_started = true;
        this->on_start();
    }

    m_elapsed += delta_time;
    this->on_update(delta_time);

    bool completed = m_duration >= 0.0f && m_elapsed >= m_duration;

    if (m_is_finish_requested || completed) {
        m_is_finished = true;
        this->on_finish();
    }
}

bool Effect::is_blocking() const {
    return m_blocks && !m_is_finished;
}

float Effect::get_progress() const {
    if (m_duration <= 0.0f) {
        return 1.0f;
    }

    return std::min(1.0f, m_elapsed / m_duration);
}

// ============================================================================
// SequenceEffect
// ============================================================================

SequenceEffect* SequenceEffect::add(Effect* step) {
    m_steps.push_back(std::unique_ptr<Effect>(step));
    return this;
}

bool SequenceEffect::is_blocking() const {
    if (this->is_finished()) {
        return false;
    }

    if (m_blocks) {
        return true;
    }

    // Steps that haven't started yet count
    for (size_t i = m_index; i < m_steps.size(); ++i) {
        if (m_steps[i]->is_blocking()) {
            return true;
        }
    }

    return false;
}

void SequenceEffect::render() const {
    if (m_index < m_steps.size()) {
        m_steps[m_index]->render();
    }
}

void SequenceEffect::on_update(float delta_time) {
    float time = delta_time;

    while (m_index < m_steps.size()) {
        Effect& step = *m_steps[m_index];
        step.update(time);

        if (!step.is_finished()) {
            return;
        }

        ++m_index;
        time = 0.0f;
    }

    this->finish();
}

// ============================================================================
// ParallelEffect
// ============================================================================

ParallelEffect* ParallelEffect::add(Effect* child) {
    m_children.push_back(std::unique_ptr<Effect>(child));
    return this;
}

bool ParallelEffect::is_blocking() const {
    if (this->is_finished()) {
        return false;
    }

    if (m_blocks) {
        return true;
    }

    for (const auto& child : m_children) {
        if (child->is_blocking()) {
            return true;
        }
    }

    return false;
}

void ParallelEffect::render() const {
    for (const auto& child : m_children) {
        if (!child->is_finished()) {
            child->render();
        }
    }
}

void ParallelEffect::on_update(float delta_time) {
    bool all_finished = true;

    for (const auto& child : m_children) {
        child->update(delta_time);

        if (!child->is_finished()) {
            all_finished = false;
        }
    }

    if (all_finished) {
        this->finish();
    }
}