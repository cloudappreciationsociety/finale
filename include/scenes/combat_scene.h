#pragma once

#include <memory>
#include <random>

#include "cards/card.h"
#include "cards/deck.h"
#include "common.h"
#include "enemy.h"
#include "player.h"
#include "room.h"
#include "scenes/scene.h"
#include "ui/icon.h"
#include "ui/rewards.h"

class CombatScene: public Scene {
public:
    enum class Turn { Player, Enemy };
    enum class Status { Win, Lose, Ongoing };

private:
    ui::Icon m_mana_indicator;
    ui::Icon m_end_turn_button;
    ui::RewardsScreen m_rewards;

    bool m_is_combat_over = false; // True when the result has been decided
    bool m_is_combat_finished = false; // True when all combat over effects have finished
    bool m_is_outcome_handled = false;
    Status m_result = Status::Ongoing;

public:
    Player* m_player = nullptr;

    std::vector<std::unique_ptr<Card>>* m_starting_cards = nullptr;
    Deck m_deck;

    uint32_t m_turn_number = 0;
    Turn m_turn_state = Turn::Player;
    bool m_is_turn_state_complete = false;

    std::vector<Enemy*> m_enemies;

    CombatContext m_combat_context;
    RoomType m_room_type = RoomType::Normal;

private:
    void start_player_turn();
    void end_player_turn();
    void start_enemy_turn();
    void end_enemy_turn();

    void change_turn_state();
    void highlight_aim_target() const;
    bool can_act() const;

    void update_outcome(bool is_blocked);
    void open_rewards();

public:
    CombatScene();

    void set_deck(std::vector<std::unique_ptr<Card>>& cards);
    // False if the room id is unknown
    bool load_room(const std::string& room_id);
    Enemy* get_enemy_target() const;

    Status get_status() const;

    void initialize() override;
    void update(float delta_time) override;
    void render() const override;
    void render_ui() override;
    void shutdown() override;
};
