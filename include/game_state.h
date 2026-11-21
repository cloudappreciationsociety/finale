#pragma once

#include <cstdint>
#include <memory>

#include "cards/card.h"
#include "common.h"
#include "map.h"
#include "player.h"
#include "scene.h"

class GameState {
public:
    uint32_t m_gold = 0;
    std::vector<std::unique_ptr<Card>> m_deck;
    uint32_t m_current_level = 1;
    Map m_map;

    std::unique_ptr<Player> m_player;

    Scene* m_current_scene = nullptr;
    SceneId m_next_scene_id = SceneId::Combat;

private:
    void switch_scene();

public:
    GameState();

    void reset();
    void start_level();

    void update(float delta_time);
    void render();
    void render_ui();
};