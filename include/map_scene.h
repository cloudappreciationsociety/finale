#pragma once

#include "map.h"
#include "player.h"
#include "scene.h"
#include "ui/icon.h"

class MapScene: public Scene {
private:
    Map* m_map = nullptr;
    std::vector<std::unique_ptr<ui::Icon>> m_level_icons;

public:
    Player* m_player = nullptr;

public:
    MapScene();

    void load_map(Map* map);

    void initialize() override;
    void update(float delta_time) override;
    void render_ui() const override;
    void shutdown() override;
};