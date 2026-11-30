#pragma once

#include "cards/shared.h"
#include "entity.h"
#include "ui/icon.h"
#include "ui/ui.h"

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

    int32_t m_name_font_size = 0;

    mutable ui::TextLayout m_description_layout;

public:
    const CardDefinition* m_def = nullptr;
    int32_t m_z_index = 0;
    std::string m_description_formatted;

public:
    static bool pose_contains_point(Vector2 position, float degrees, float scale, Vector2 point);

    CardModel(const CardDefinition* def);

    void render() const override;

    bool contains_point(Vector2 point) const;

    float get_scale() const {
        return m_size.x / BASE_WIDTH;
    }

    void set_scale(float scale) {
        m_size = {BASE_WIDTH * scale, BASE_HEIGHT * scale};
    }
};
