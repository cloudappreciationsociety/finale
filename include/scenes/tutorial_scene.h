#pragma once

#include "cards/card.h"
#include "scenes/scene.h"
#include "ui/widgets.h"

class TutorialScene: public Scene {
private:
    struct Page {
        std::string header;
        ui::Icon image;
    };

    ui::Icon m_exit_button;
    ui::Icon m_prev_page_button;
    ui::Icon m_next_page_button;
    std::vector<Page> m_pages;
    size_t m_current_page = 0;

public:
    TutorialScene();

    void initialize() override;
    void update(float delta_time) override;
    void render_ui() override;
    void shutdown() override;
};