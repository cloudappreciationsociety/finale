#pragma once

class EffectPlayer {
public:
    static EffectPlayer& get() {
        static EffectPlayer instance;
        return instance;
    }

    void update(float delta_time);
    void render() const;

private:
    EffectPlayer() = default;
    ~EffectPlayer() = default;
};