#include "card.h"

#include <cmath>
#include <fstream>
#include <iostream>

#include "asset_manager.h"
#include "rlgl.h"

// ============================================================================
// CardModel
// ============================================================================

CardModel::CardModel(const CardDefinition* def) :
    Entity(AssetManager::get().get_texture("card_bg")),
    m_art_frame(AssetManager::get().get_texture("card_art_frame")),
    m_name(AssetManager::get().get_texture("card_name")),
    m_art(AssetManager::get().get_texture(def->art)),
    m_cost_icon("i_mana"),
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
    m_cost_icon.m_texture.m_position = {
        -(CardModel::BASE_WIDTH * 0.5f) + COST_ICON_OFFSET,
        -(CardModel::BASE_HEIGHT * 0.5f) + COST_ICON_OFFSET
    };
    m_cost_icon.m_texture.m_size = {CardModel::BASE_WIDTH * 0.25f, CardModel::BASE_WIDTH * 0.25f};
    m_cost_icon.m_texture.m_rotation = 0.0f;

    m_cost_text = (def->cost < 0) ? "X" : std::to_string(def->cost);

    m_name_font_size =
        ui::fit_font_size("main", def->display_name, CardModel::BASE_WIDTH * 0.8f, 24);

    m_description_layout = ui::fit_text(
        "main",
        def->description,
        {CardModel::BASE_WIDTH * 0.8f, CardModel::BASE_HEIGHT * 0.5f},
        18,
        12,
        CardModel::DESCRIPTION_LINE_SPACING
    );
}

bool CardModel::contains_point(Vector2 point) const {
    // Undo the render transform: translate, then rotate back, then unscale
    float radians = -m_angle * DEG2RAD;
    float cosine = std::cos(radians);
    float sine = std::sin(radians);

    float dx = point.x - m_position.x;
    float dy = point.y - m_position.y;

    float scale = this->get_scale();
    float local_x = (dx * cosine - dy * sine) / scale;
    float local_y = (dx * sine + dy * cosine) / scale;

    return std::fabs(local_x) <= BASE_WIDTH / 2.0f && std::fabs(local_y) <= BASE_HEIGHT / 2.0f;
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

    ui::text_block(
        "main",
        m_description_layout.lines,
        {0.0f, CardModel::BASE_HEIGHT * 0.225f},
        m_description_layout.font_size,
        CardModel::DESCRIPTION_LINE_SPACING,
        BLACK
    );

    m_cost_icon.render();
    ui::text_outlined(
        "main",
        m_cost_text.c_str(),
        m_cost_icon.m_texture.m_position,
        30,
        WHITE,
        1.5f,
        BLACK,
        ui::Anchor::Center
    );

    rlPopMatrix();
}

// ============================================================================
// Card
// ============================================================================

using json = nlohmann::json;

std::unordered_map<std::string, CardDefinition> Card::definitions;

static CardDefinition build_card_def(const std::string& id, const json& data) {
    CardDefinition cd;

    cd.id = id;
    cd.display_name = data.at("display_name");
    cd.art = data.at("art");
    cd.cost = data.at("cost");
    cd.description = data.value("description", "");

    static const std::unordered_map<std::string, CardType> CARD_TYPES =
        {{"attack", CardType::Attack}, {"skill", CardType::Skill}, {"power", CardType::Power}};
    cd.type = CARD_TYPES.at(data.at("type"));

    static const std::unordered_map<std::string, CardElement> CARD_ELEMENTS =
        {{"neutral", CardElement::Neutral}, {"fire", CardElement::Fire}, {"ice", CardElement::Ice}};
    cd.element = CARD_ELEMENTS.at(data.value("element", "neutral"));

    cd.properties = data.at("properties");

    return cd;
}

bool Card::load_card_defs(const std::string& path) {
    std::ifstream file(path);

    if (!file.is_open()) {
        std::cerr << "Unable to open card data file.\n";
        return false;
    }

    try {
        json data = json::parse(file);
        bool all_loaded = true;

        for (auto it = data.begin(); it != data.end(); ++it) {
            const std::string card_id = it.key();

            try {
                Card::definitions.emplace(card_id, build_card_def(card_id, it.value()));
            } catch (const std::exception& e) {
                std::cerr << "Failed to load card '" << card_id << "': " << e.what() << '\n';
                all_loaded = false;
            }
        }

        return all_loaded;
    } catch (const json::parse_error& e) {
        std::cerr << "JSON syntax error: " << e.what() << '\n';
        return false;
    } catch (const json::exception& e) {
        std::cerr << "JSON error: " << e.what() << '\n';
        return false;
    }
}

Card::Card(const std::string& id) : m_data(Card::definitions.at(id)), m_model(&m_data) {
    m_target_position = m_model.m_position;
    m_target_angle = m_model.m_angle;
    m_target_scale = m_model.get_scale();
}

void Card::set_pose(Vector2 position, float angle, float scale, bool snap) {
    m_target_position = position;
    m_target_angle = angle;
    m_target_scale = scale;

    if (snap) {
        m_model.m_position = position;
        m_model.m_angle = angle;
        m_model.set_scale(scale * (m_is_hovered ? HOVER_SCALE : 1.0f));
    }
}

void Card::update(float delta_time) {
    // Exponential smoothing
    const float t = 1.0f - std::exp(-EASE_SPEED * delta_time);

    const float scale_target = m_target_scale * (m_is_hovered ? HOVER_SCALE : 1.0f);

    m_model.m_position.x += (m_target_position.x - m_model.m_position.x) * t;
    m_model.m_position.y += (m_target_position.y - m_model.m_position.y) * t;
    m_model.m_angle += (m_target_angle - m_model.m_angle) * t;

    const float scale = m_model.get_scale();
    m_model.set_scale(scale + (scale_target - scale) * t);
}

void Card::render() const {
    m_model.render();
}