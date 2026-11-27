#include "map_scene.h"

#include <unordered_map>

static const std::unordered_map<LevelType, std::string> LEVEL_TEXTURES = {
    {LevelType::Combat, "i_map_enemy"},
    {LevelType::Boss, "i_map_boss"},
    {LevelType::Merchant, "i_map_merchant"},
    {LevelType::EliteCombat, "i_map_elite"},
    {LevelType::Rest, "i_map_rest"},
};

MapScene::MapScene() : Scene(SceneId::Map) {}

void MapScene::load_map(Map* map) {
    m_map = map;

    m_level_icons.clear();

    for (auto level : m_map->m_levels) {
        Vector2 position = {
            level->position.x * constants::SCREEN_SIZE.x,
            level->position.y * constants::SCREEN_SIZE.y
        };

        const bool is_boss = level->type == LevelType::Boss;
        const float size = is_boss ? 175.0f : 100.0f;

        ui::Icon* icon = new ui::Icon;
        icon->set_texture(LEVEL_TEXTURES.at(level->type))
            .set_position(position)
            .set_size({size, size});

        m_level_icons.emplace_back(std::move(icon));
    }
}

void MapScene::initialize() {
    Scene::initialize();

    this->load_background("bg_map");
}

void MapScene::update(float delta_time) {
    for (size_t i = 0; i < m_map->m_levels.size(); ++i) {
        auto icon = m_level_icons.at(i).get();

        if (i == m_map->m_next_index) {
            icon->m_is_clickable = true;
        } else {
            icon->reset_state();
            icon->m_is_clickable = false;
        }
    }

    auto next_level = m_map->get_next_level();
    auto next_level_icon = m_level_icons.at(m_map->m_next_index).get();
    next_level_icon->update(true);

    if (next_level_icon->m_is_pressed) {
        switch (next_level->type) {
            case (LevelType::Combat): {
                m_next_scene_id = SceneId::Combat;
                break;
            }
            default:
                break;
        }
    }
}

void MapScene::render_ui() const {
    // Draw lines between each level
    for (auto level : m_map->m_levels) {
        Vector2 from = {
            level->position.x * constants::SCREEN_SIZE.x,
            level->position.y * constants::SCREEN_SIZE.y
        };

        for (auto next : level->adj_levels) {
            Vector2 to = {
                next->position.x * constants::SCREEN_SIZE.x,
                next->position.y * constants::SCREEN_SIZE.y
            };

            DrawLineEx(from, to, 4.0f, Fade(WHITE, 0.6f));
        }
    }

    for (size_t i = 0; i < m_map->m_levels.size(); ++i) {
        ui::Icon* icon = m_level_icons.at(i).get();

        Color color = WHITE;
        if (i < m_map->m_next_index) {
            color = Fade(color, 0.35f);
        } else if (i > m_map->m_next_index) {
            color = Fade(color, 0.5f);
        }

        icon->m_texture.m_tint = color;
        icon->render();
    }
}

void MapScene::shutdown() {
    m_map = nullptr;

    m_level_icons.clear();

    Scene::shutdown();
}
