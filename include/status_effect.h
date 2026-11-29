#pragma once

#include <cstdint>
#include <string>

struct StatusEffectTooltipData {
    std::string display_name;
    std::string description;
    std::string texture;
};

class Actor;
class SequenceEffect;

class StatusEffect {
public:
    static constexpr int32_t INFINITE_TURNS = -1;

public:
    std::string m_type;
    int32_t m_turns_remaining;

public:
    explicit StatusEffect(std::string type, int32_t turns_remaining = INFINITE_TURNS);

    virtual ~StatusEffect() {}

    virtual StatusEffectTooltipData get_tooltip_data() const = 0;

    virtual int32_t get_display_number() const {
        return m_turns_remaining;
    };

    virtual void stack(const StatusEffect& other);

    void tick();
    virtual void on_end_of_turn(Actor&, SequenceEffect&) {};
    virtual bool is_expired() const;

    virtual void on_expired(Actor&, SequenceEffect&) {};
};

class Vulnerable: public StatusEffect {
public:
    static constexpr float DAMAGE_MULTIPLIER = 1.5f;

public:
    explicit Vulnerable(int32_t turns);

    StatusEffectTooltipData get_tooltip_data() const override;
    float modify_damage_taken(float damage) const;
};

class Strength: public StatusEffect {
public:
    int32_t m_amount;

public:
    explicit Strength(int32_t amount);

    StatusEffectTooltipData get_tooltip_data() const override;
    int32_t get_display_number() const override;

    void stack(const StatusEffect& other) override;
    float modify_damage_dealt(float damage) const;
    bool is_expired() const override;
};

class Exploding: public StatusEffect {
public:
    int32_t m_damage;

public:
    explicit Exploding(int32_t turns, int32_t damage);

    StatusEffectTooltipData get_tooltip_data() const override;

    virtual void on_expired(Actor& owner, SequenceEffect& sequence) override;
};