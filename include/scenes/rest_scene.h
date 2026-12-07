#pragma once

#include "cards/card.h"
#include "player.h"
#include "scenes/scene.h"
#include "ui/card_choice.h"

class RestScene: public Scene {
private:
    ui::CardChoice m_card_choice;
    bool m_has_chosen = false; // Rested or cooked; the scene is fading out

public:
    Player* m_player = nullptr;
    std::vector<std::unique_ptr<Card>>* m_deck = nullptr;

private:
    float get_heal_amount() const;
    void leave(float fade_seconds);

public:
    RestScene();

    void initialize() override;
    void update(float delta_time) override;
    void render() const override;
    void render_ui() override;
    void shutdown() override;
};
