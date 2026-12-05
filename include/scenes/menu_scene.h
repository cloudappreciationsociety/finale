#pragma once

#include "scenes/scene.h"
#include "ui/icon.h"

class MainMenuScene: public Scene {
private:
    ui::Icon m_title;
    ui::Icon m_play_button;
    ui::Icon m_tutorial_button;
    ui::Icon m_quit_button;

public:
    MainMenuScene();

    void initialize() override;
    void update(float delta_time) override;
    void render_ui() const override;
    void shutdown() override;
};

class WinScene: public Scene {
private:
    ui::Icon m_main_menu_button;
    ui::Icon m_quit_button;

public:
    WinScene();

    void initialize() override;
    void update(float delta_time) override;
    void render_ui() const override;
    void shutdown() override;
};

class LoseScene: public Scene {
private:
    ui::Icon m_main_menu_button;
    ui::Icon m_quit_button;

public:
    LoseScene();

    void initialize() override;
    void update(float delta_time) override;
    void render_ui() const override;
    void shutdown() override;
};