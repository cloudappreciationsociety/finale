#pragma once

#include "scene.h"
#include "ui/icon.h"

class MainMenuScene: public Scene {
private:
    ui::Icon m_play_button;
    ui::Icon m_tutorial_button;
    ui::Icon m_quit_button;

public:
    MainMenuScene();

    void initialize() override;
    void update(float delta_time) override;
    void render_ui() const override;
};