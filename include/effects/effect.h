#pragma once

enum class EffectType {};

enum class EffectResolveType {

};

class Effect {
public:
    float m_lifetime;

public:
    Effect();

    virtual void update(float delta_time);
    virtual void render() const;
};