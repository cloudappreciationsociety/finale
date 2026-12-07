#include "scenes/map_scene.h"

#include <unordered_map>

#include "audio.h"
#include "ui/icon.h"
#include "ui/topbar.h"
#include "ui/ui.h"
#include "ui/widgets.h"

static const std::unordered_map<LevelType, std::string> LEVEL_TEXTURES = {
    {LevelType::Combat, "i_map_enemy"},
    {LevelType::Boss, "i_map_boss"},
    {LevelType::Merchant, "i_map_merchant"},
    {LevelType::EliteCombat, "i_map_elite"},
    {LevelType::Rest, "i_map_rest"},
};

static SceneId scene_for(LevelType type) {
    switch (type) {
        case (LevelType::Combat):
            return SceneId::Combat;
        case (LevelType::Rest):
            return SceneId::Rest;
        case (LevelType::Merchant):
            return SceneId::Merchant;
        case (LevelType::EliteCombat):
            return SceneId::EliteCombat;
        case (LevelType::Boss):
            return SceneId::Boss;
        default:
            return SceneId::NoScene;
    }
}

static Vector2 to_screen(Vector2 fraction) {
    return {fraction.x * constants::SCREEN_SIZE.x, fraction.y * constants::SCREEN_SIZE.y};
}

MapScene::MapScene() : Scene(SceneId::Map) {}

void MapScene::load_map(Map* map) {
    m_map = map;
}

void MapScene::initialize() {
    Scene::initialize();

    this->load_background("bg_map");
    Audio::get().play_music("music_map");
}

void MapScene::update(float) {}

void MapScene::render_ui() {
    ui::text(
        "main",
        TextFormat("Map - Level %i", m_map->m_next_index + 1),
        to_screen({0.5f, 0.1f}),
        32,
        BLACK
    );

    // Lines between each level
    for (auto level : m_map->m_levels) {
        for (auto next : level->adj_levels) {
            DrawLineEx(
                to_screen(level->position),
                to_screen(next->position),
                4.0f,
                Fade(WHITE, 0.6f)
            );
        }
    }

    for (size_t i = 0; i < m_map->m_levels.size(); ++i) {
        const Level* level = m_map->m_levels[i];
        const float size = (level->type == LevelType::Boss) ? 175.0f : 100.0f;

        ui::Icon icon;
        icon.set_texture(LEVEL_TEXTURES.at(level->type))
            .set_position(to_screen(level->position))
            .set_size({size, size});
        icon.m_hover_scale = 1.05f;

        // Only the next level can be entered; the rest are faded
        if (i == m_map->m_next_index) {
            icon.set_size({size * 1.35f, size * 1.35f});

            if (ui::button(icon)) {
                m_next_scene_id = scene_for(level->type);
            }
        } else {
            icon.m_texture.m_tint = Fade(WHITE, (i < m_map->m_next_index) ? 0.35f : 0.5f);
        }

        icon.render();
    }

    ui::topbar(*m_player);
}

void MapScene::shutdown() {
    Audio::get().stop_active_music();

    m_map = nullptr;

    Scene::shutdown();
}
