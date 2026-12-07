#pragma once

#include "map.h"
#include "player.h"
#include "scenes/scene.h"

class MapScene: public Scene {
private:
    Map* m_map = nullptr;

public:
    Player* m_player = nullptr;

public:
    MapScene();

    void load_map(Map* map);

    void initialize() override;
    void update(float delta_time) override;
    void render_ui() override;
    void shutdown() override;
};
