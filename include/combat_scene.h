#pragma once

#include <memory>
#include <random>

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

private:
    std::mt19937 m_random_gen;
    uint32_t m_cards_to_draw = 0;
    float m_draw_timer = 0.0f;

public:
    Player* m_player = nullptr;

    const std::vector<std::unique_ptr<Card>>* m_deck = nullptr;
    std::vector<Card*> m_hand;
    std::vector<Card*> m_draw_pile;
    std::vector<Card*> m_discard_pile;

    uint32_t m_turn_number = 0;
    Turn m_turn_state = Turn::Player;
    bool m_is_turn_state_complete = false;

    std::vector<Enemy*> m_enemies;

private:
    void shuffle_cards(std::vector<Card*>& cards);
    void start_player_turn();
    void end_player_turn();
    void start_enemy_turn();
    void end_enemy_turn();

    void draw_cards();
    void queue_draw(uint32_t count);
    bool draw_card();
    void discard_hand();

    void layout_hand();
    void render_hand() const;

public:
    CombatScene();

    void load_room(const std::string& room_name);
    void initialize() override;
    void update(float delta_time) override;
    void render() const override;
    void render_ui() const override;
    void shutdown() override;
};