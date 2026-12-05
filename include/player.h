#pragma once

#include "actor.h"
#include "relic.h"

class Player: public Actor {
public:
    uint32_t m_mana = 0;
    uint32_t m_max_mana = 3;

    uint32_t m_gold = 99;

    std::vector<std::unique_ptr<Relic>> m_relics;

    // For shader
    float m_hit_health_ratio = 1.0f;
    float m_time_since_hit = 1000.0f;

public:
    Player();

    float take_damage(float damage) override;
    void update(float delta_time) override;

    void spend_mana(uint32_t amount);

    void on_start_of_turn() override;
    void on_end_of_turn() override;

    void add_relic(Relic* relic);
    bool has_relic(const std::string& id) const;

    void reset_shader_params() {
        m_hit_health_ratio = 1.0f;
        m_time_since_hit = 1000.0f;
    }
};