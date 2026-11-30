#include "cards/card_model.h"

#include "asset_manager.h"
#include "rlgl.h"

static std::string card_type_to_string(CardType type) {
    switch (type) {
        case (CardType::Attack): {
            return "Attack";
        }
        case (CardType::Power): {
            return "Power";
        }
        case (CardType::Skill): {
            return "Skill";
        }
        default:
            return "";
    }
}

bool CardModel::pose_contains_point(Vector2 position, float degrees, float scale, Vector2 point) {
    float radians = -degrees * DEG2RAD;
    float cosine = std::cos(radians);
    float sine = std::sin(radians);

    float dx = point.x - position.x;
    float dy = point.y - position.y;

    float local_x = dx * cosine - dy * sine;
    float local_y = dx * sine + dy * cosine;

    return std::fabs(local_x) <= CardModel::BASE_WIDTH * scale / 2.0f
        && std::fabs(local_y) <= CardModel::BASE_HEIGHT * scale / 2.0f;
}

CardModel::CardModel(const CardDefinition* def) :
    Entity(AssetManager::get().get_texture("card_bg")),
    m_art_frame(AssetManager::get().get_texture("card_art_frame")),
    m_name(AssetManager::get().get_texture("card_name")),
    m_art(AssetManager::get().get_texture(def->art)),
    m_def(def) {
    // The BG texture is 32x32 but 4 pixels on each side are blank
    m_texture.m_position = {0.0f, 0.0f};
    m_texture.m_uv_origin = {0.125f, 0.0f};
    m_texture.m_uv_size = {0.75f, 1.0f};
    m_texture.m_size = {CardModel::BASE_WIDTH, CardModel::BASE_HEIGHT};
    m_texture.m_rotation = 0.0f;

    m_art_frame.m_position = {0.0f, 0.0f};
    m_art_frame.m_size = {CardModel::BASE_WIDTH, CardModel::BASE_HEIGHT};
    m_art_frame.m_rotation = 0.0f;

    m_name.m_position = {0.0f, -(CardModel::BASE_HEIGHT * 0.425f)};
    m_name.m_size = {CardModel::BASE_WIDTH, 200.0f};
    m_name.m_rotation = 0.0f;

    m_art.m_position = {0.0f, -(CardModel::BASE_HEIGHT * 0.225f)};
    m_art.m_size = {CardModel::BASE_HEIGHT * 0.35f, CardModel::BASE_HEIGHT * 0.35f};
    m_art.m_rotation = 0.0f;

    static constexpr float COST_ICON_OFFSET = 15.0f;
    m_cost_icon.set_texture("i_mana")
        .set_position(
            {-(CardModel::BASE_WIDTH * 0.5f) + COST_ICON_OFFSET,
             -(CardModel::BASE_HEIGHT * 0.5f) + COST_ICON_OFFSET}
        )
        .set_size({CardModel::BASE_WIDTH * 0.25f, CardModel::BASE_WIDTH * 0.25f});

    m_cost_icon.m_text = (def->cost < 0) ? "X" : std::to_string(def->cost);
    m_cost_icon.m_font_size = 30;

    m_name_font_size =
        ui::fit_font_size("main", def->display_name, CardModel::BASE_WIDTH * 0.75f, 24);
}

bool CardModel::contains_point(Vector2 point) const {
    return CardModel::pose_contains_point(m_position, m_angle, this->get_scale(), point);
}

void CardModel::render() const {
    if (!this->should_render()) {
        return;
    }

    const float scale = this->get_scale();

    // One transform for the whole card
    rlPushMatrix();
    rlTranslatef(m_position.x, m_position.y, 0.0f);
    rlRotatef(m_angle, 0.0f, 0.0f, 1.0f);
    rlScalef(scale, scale, 1.0f);

    m_texture.render(); // 1) Background
    m_art.render(); // 2) Art, behind the frame's transparent window
    m_art_frame.render(); // 3) Frame hides the art's edges
    m_name.render(); // 4) Name plate overlaps the frame's bottom edge

    ui::text_outlined(
        "main",
        m_def->display_name.c_str(),
        m_name.m_position,
        m_name_font_size,
        WHITE,
        2.0f,
        BLACK,
        ui::Anchor::Center
    );

    ui::text_outlined(
        "main",
        card_type_to_string(m_def->type).c_str(),
        {0.0f, CardModel::BASE_HEIGHT * 0.02f},
        18,
        WHITE,
        2.0f,
        BLACK,
        ui::Anchor::Center
    );

    m_description_layout = ui::fit_text(
        "main",
        m_description_formatted,
        {CardModel::BASE_WIDTH * 0.8f, CardModel::BASE_HEIGHT * 0.5f},
        18,
        12,
        CardModel::DESCRIPTION_LINE_SPACING
    );

    ui::text_block(
        "main",
        m_description_layout.lines,
        {0.0f, CardModel::BASE_HEIGHT * 0.225f},
        m_description_layout.font_size,
        CardModel::DESCRIPTION_LINE_SPACING,
        BLACK
    );

    m_cost_icon.render();

    rlPopMatrix();
}
