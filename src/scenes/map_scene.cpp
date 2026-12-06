#include "scenes/map_scene.h"

#include <unordered_map>

#include "audio.h"
#include "ui/ui_manager.h"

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

    m_level_buttons.clear();
}

void MapScene::initialize() {
    Scene::initialize();

    this->load_background("bg_map");
    Audio::get().play_music("music_map");

    for (auto level : m_map->m_levels) {
        Vector2 position = {
            level->position.x * constants::SCREEN_SIZE.x,
            level->position.y * constants::SCREEN_SIZE.y
        };

        const bool is_boss = level->type == LevelType::Boss;
        const float size = is_boss ? 175.0f : 100.0f;

        ui::Manager& manager = ui::Manager::get();
        ui::Button* button = manager.add(ui::LayerId::Hud, new ui::Button({size, size}));
        button->m_icon.set_texture(LEVEL_TEXTURES.at(level->type));
        button->set_center(position);
        button->m_on_click = [this, level]() {
            switch (level->type) {
                case (LevelType::Combat): {
                    m_next_scene_id = SceneId::Combat;
                    break;
                }
                case (LevelType::Rest): {
                    m_next_scene_id = SceneId::Rest;
                    break;
                }
                case (LevelType::Merchant): {
                    m_next_scene_id = SceneId::Merchant;
                    break;
                }
                case (LevelType::EliteCombat): {
                    m_next_scene_id = SceneId::EliteCombat;
                    break;
                }
                case (LevelType::Boss): {
                    m_next_scene_id = SceneId::Boss;
                    break;
                }
                default:
                    break;
            }
        };

        m_level_buttons.emplace_back(button);
    }
}

void MapScene::update(float) {
    for (size_t i = 0; i < m_map->m_levels.size(); ++i) {
        auto button = m_level_buttons.at(i);

        if (i == m_map->m_next_index) {
            button->m_icon.m_is_clickable = true;
        } else {
            button->m_icon.reset_state();
            button->m_icon.m_is_clickable = false;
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
        auto button = m_level_buttons.at(i);

        Color color = WHITE;
        if (i < m_map->m_next_index) {
            color = Fade(color, 0.35f);
        } else if (i > m_map->m_next_index) {
            color = Fade(color, 0.5f);
        }

        button->m_icon.m_texture.m_tint = color;
    }
}

void MapScene::shutdown() {
    Audio::get().stop_active_music();

    m_map = nullptr;

    m_level_buttons.clear();
    ui::Manager::get().clear();

    Scene::shutdown();
}
