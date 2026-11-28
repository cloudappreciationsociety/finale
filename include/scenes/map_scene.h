#pragma once

#include "map.h"
#include "player.h"
#include "scenes/scene.h"
#include "ui/base_elements.h"
#include "ui/icon.h"

class MapScene: public Scene {
private:
    Map* m_map = nullptr;
    std::vector<ui::Button*> m_level_buttons;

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