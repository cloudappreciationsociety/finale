#pragma once

#include <cstdint>
#include <memory>

#include "cards/card.h"
#include "common.h"
#include "map.h"
#include "player.h"
#include "scenes/scene.h"

class GameState {
public:
    std::vector<std::unique_ptr<Card>> m_deck;
    uint32_t m_current_level = 1;
    Map m_map;

    std::unique_ptr<Player> m_player;

    Scene* m_current_scene = nullptr;

    std::unordered_map<SceneId, std::unique_ptr<Scene>> m_scenes;

    bool m_should_quit = false;
    bool m_started_run = false;

private:
    void switch_scene();

    SceneId get_next_scene_id() const {
        return m_current_scene ? m_current_scene->m_next_scene_id : SceneId::NoScene;
    }

public:
    GameState();

    void reset();
    void abandon_run();

    void update(float delta_time);
    void render();
    void render_ui();
};
