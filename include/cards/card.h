#pragma once

#include "cards/card_model.h"
#include "cards/shared.h"

class Card {
public:
    static constexpr float HOVER_SCALE = 1.25f;
    static constexpr float EASE_SPEED = 14.0f;

    static std::unordered_map<std::string, CardDefinition> definitions;

    // Initialized in ./effect_functions.cpp
    static std::unordered_map<std::string, CardEffectFunction> effect_functions;

private:
    Vector2 m_target_position;
    float m_target_angle;
    float m_target_scale;

public:
    CardDefinition m_data;
    CardModel m_model;
    bool m_is_hovered = false;

    CombatContext* m_combat_context = nullptr;

public:
    static bool load_card_defs(const std::string& path);
    static std::vector<std::string> pick_random_card_ids(size_t count);

    explicit Card(const std::string& id);

    // Card(const Card&) = delete;
    // Card& operator=(const Card&) = delete;

    bool should_discard_on_play() const;
    bool can_play() const;
    void play(Enemy* target);

    void update(float delta_time);
    void render() const;

    CardModel& get_model() {
        return m_model;
    }

    // Where the card should rest (slot in hand); either eases or snaps there
    void set_pose(Vector2 position, float angle, float scale, bool snap = false);

    bool contains_point(Vector2 point) const {
        return m_model.contains_point(point);
    }
};