#pragma once

#include "cards/card.h"
#include "player.h"
#include "scenes/scene.h"
#include "ui/base_elements.h"

class RestScene: public Scene {
private:
    ui::Button* m_rest_button = nullptr;
    ui::Button* m_card_choice_button = nullptr;

public:
    Player* m_player = nullptr;
    std::vector<std::unique_ptr<Card>>* m_deck = nullptr;

private:
    float get_heal_amount() const;

public:
    RestScene();

    void initialize() override;
    void update(float delta_time) override;
    void render() const override;
    void render_ui() const override;
    void shutdown() override;
};