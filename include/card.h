#pragma once

#include <cstdint>
#include <string>

#include "entity.h"
#include "ui.h"

enum class CardType { Attack, Skill, Power };

struct CardData {
    std::string id;
    std::string display_name;
    std::string description;
    int32_t cost;
    std::string art;
    CardType type;
};

// The rendered model of a card.
class CardModel: public Entity {
public:
    static constexpr float BASE_WIDTH = 240.0f;
    static constexpr float BASE_HEIGHT = 300.0f;
    static constexpr float DESCRIPTION_LINE_SPACING = 1.15f;

private:
    TextureInstance m_art_frame;
    TextureInstance m_name;
    TextureInstance m_art;
    ui::Icon m_cost_icon;

public:
    const CardData& m_data;

private:
    std::string m_cost_text;
    int32_t m_name_font_size = 0;
    ui::TextLayout m_description_layout;

public:
    CardModel(const CardData& data);

    void render() const override;

    bool contains_point(Vector2 point) const;

    float get_scale() const {
        return m_size.x / BASE_WIDTH;
    }

    void set_scale(float scale) {
        m_size = {BASE_WIDTH * scale, BASE_HEIGHT * scale};
    }
};

class Card {
public:
    static constexpr float HOVER_SCALE = 1.25f;
    static constexpr float EASE_SPEED = 14.0f;

private:
    CardModel m_model;
    Vector2 m_target_position;
    float m_target_angle;
    float m_target_scale;
    bool m_is_hovered = false;

public:
    explicit Card(const CardData& data);

    Card(const Card&) = delete;
    Card& operator=(const Card&) = delete;

    const CardData& get_data() const {
        return m_model.m_data;
    }

    CardModel& get_model() {
        return m_model;
    }

    // Where the card should rest (slot in hand); either eases or snaps there
    void set_pose(Vector2 position, float angle, float scale, bool snap = false);

    void set_hovered(bool hovered) {
        m_is_hovered = hovered;
    }

    bool is_hovered() const {
        return m_is_hovered;
    }

    bool contains_point(Vector2 point) const {
        return m_model.contains_point(point);
    }

    void update(float delta_time);
    void render() const;
};