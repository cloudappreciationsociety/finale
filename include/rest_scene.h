#pragma once

#include "player.h"
#include "scene.h"

class RestScene: public Scene {
public:
    Player* m_player = nullptr;

public:
    RestScene();

    void initialize() override;
    void update(float delta_time) override;
    void render() const override;
    void render_ui() const override;
    void shutdown() override;
};