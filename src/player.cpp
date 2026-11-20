#include "player.h"

#include "asset_manager.h"

Player::Player() : Actor(AssetManager::get().get_texture("sorcerer")) {
    m_display_name = "You";
}

void Player::update(float delta_time) {
    if (!this->should_update()) {
        return;
    }

    Actor::update(delta_time);
}

void Player::on_start_of_turn() {
    // Replenish mana
    m_mana = m_max_mana;

    Actor::on_start_of_turn();
}

void Player::on_end_of_turn() {
    Actor::on_end_of_turn();
}