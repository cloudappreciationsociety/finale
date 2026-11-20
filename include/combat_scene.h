#pragma once

#include <memory>

#include "card.h"
#include "common.h"
#include "enemy.h"
#include "player.h"
#include "scene.h"

struct EnemySpawn {
    Enemy::Type type;
    float health; // 0 means use default
    Vector2 position; // Fractions of screen size: (0, 0) top-left, (1, 1) bottom-right
};

struct Room {
    std::string bg_texture;
    std::vector<EnemySpawn> spawns;
};

class CombatScene: public Scene {
public:
    enum class Turn { Player, Enemy };

public:
    Player* m_player = nullptr;

    const std::vector<Card*>* m_deck = nullptr;
    std::vector<Card*> m_hand;

    uint32_t m_turn_number = 0;
    Turn m_turn_state = Turn::Player;
    bool m_is_turn_state_complete = false;

    std::vector<Enemy*> m_enemies;

private:
    void draw_cards();

public:
    CombatScene();

    void load_room(const std::string& room_name);
    void initialize() override;
    void update(float delta_time) override;
    void render() const override;
    void render_ui() const override;
    void shutdown() override;
};