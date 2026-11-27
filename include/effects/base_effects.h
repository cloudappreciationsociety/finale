#pragma once

#include <functional>
#include <memory>
#include <vector>

// Something that plays out over time: an animation, a fade, a UI animation
class Effect {
public:
    // Scene or UI overlay
    enum class Layer { World, Overlay };

    static constexpr float OPEN_ENDED = -1.0f;

private:
    float m_elapsed = 0.0f;
    bool m_is_started = false;
    bool m_is_finished = false;
    bool m_is_finish_requested = false;

public:
    float m_duration;
    bool m_blocks;
    Layer m_layer;

protected:
    virtual void on_start() {}

    virtual void on_update(float) {}

    virtual void on_finish() {}

    // For open-ended effects: end after this update.
    void finish() {
        m_is_finish_requested = true;
    }

public:
    explicit Effect(float duration = 0.0f, bool blocks = false, Layer layer = Layer::Overlay);
    virtual ~Effect() = default;

    Effect(const Effect&) = delete;
    Effect& operator=(const Effect&) = delete;

    void update(float delta_time);

    virtual void render() const {}

    virtual bool is_blocking() const;

    bool is_finished() const {
        return m_is_finished;
    }

    float get_elapsed() const {
        return m_elapsed;
    }

    // 0 at the start, 1 at the end; always 1 for an instant effect
    float get_progress() const;
};

// Does nothing for a while, for delays in a sequence
class WaitEffect: public Effect {
public:
    explicit WaitEffect(float seconds, bool blocks = true) : Effect(seconds, blocks) {}
};

// Runs a function when reached, then finishes immediately
class CallbackEffect: public Effect {
private:
    std::function<void()> m_callback;

protected:
    void on_start() override {
        if (m_callback) {
            m_callback();
        }
    }

public:
    explicit CallbackEffect(std::function<void()> callback) :
        Effect(0.0f, false),
        m_callback(std::move(callback)) {}
};

// Plays effects one after another
class SequenceEffect: public Effect {
private:
    std::vector<std::unique_ptr<Effect>> m_steps;
    size_t m_index = 0;

protected:
    void on_update(float delta_time) override;

public:
    SequenceEffect() : Effect(OPEN_ENDED) {}

    SequenceEffect* add(Effect* step);

    bool is_blocking() const override;
    void render() const override;

    size_t effect_count() const {
        return m_steps.size();
    }
};

// Plays all of its children at once and finishes when the last one does
class ParallelEffect: public Effect {
private:
    std::vector<std::unique_ptr<Effect>> m_children;

protected:
    void on_update(float delta_time) override;

public:
    ParallelEffect() : Effect(OPEN_ENDED) {}

    ParallelEffect* add(Effect* child);

    bool is_blocking() const override;
    void render() const override;
};