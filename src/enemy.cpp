#include "enemy.h"

#include "asset_manager.h"
#include "effects/effect_player.h"
#include "raymath.h"
#include "status_effect.h"

Enemy* Enemy::from_type(Enemy::Type type) {
    Enemy* enemy = nullptr;

    switch (type) {
        case (Enemy::Type::Skeleton): {
            enemy = new Skeleton;
            break;
        }
        case (Enemy::Type::Bomb): {
            enemy = new Bomb;
            break;
        }
        case (Enemy::Type::GiantSkeleton): {
            enemy = new GiantSkeleton;
            break;
        }

        default:
            break;
    }

    return enemy;
}

const Action* Enemy::get_current_action() const {
    if (m_actions.empty()) {
        return nullptr;
    }

    return m_actions[m_cycle_index % m_actions.size()].get();
}

Intent Enemy::get_intent() const {
    const Action* action = this->get_current_action();

    return action ? action->get_intent() : Intent();
}

void Enemy::take_turn() {
    const Action* action = this->get_current_action();
    if (action == nullptr) {
        return;
    }

    action->perform(this, m_target);

    // Keep showing the previous intent until the action has fully resolved
    EffectPlayer::get().enqueue(new CallbackEffect([this]() {
        m_cycle_index = (m_cycle_index + 1) % m_actions.size();
    }));
}

void Enemy::render_ui() const {
    if (!this->should_render()) {
        return;
    }

    Actor::render_ui();

    if (this->is_alive()) {
        this->get_intent().render(m_position, m_size);
    }
}

// ============================================================================
// Skeleton
// ============================================================================

Skeleton::Skeleton() : Enemy(AssetManager::get().get_texture("skeleton")) {
    this->reset_health(50.0f);

    m_texture.m_is_flipped_x = true; // Face right

    this->add_action(new AttackAction(6.0f));
    this->add_action(new DefendAction(10.0f));
}

GiantSkeleton::GiantSkeleton() : Enemy(AssetManager::get().get_texture("skeleton")) {
    this->reset_health(50.0f);

    m_size = Vector2Scale(m_size, 1.5f);

    m_texture.m_is_flipped_x = true; // Face right

    this->add_action(new AttackAction(15.0f));
    this->add_action(new AttackAction(20.0f));
    this->add_action(new DefendAction(25.0f));
}

// ============================================================================
// Bomb
// ============================================================================

Bomb::Bomb() : Enemy(AssetManager::get().get_texture("bomb")) {
    this->reset_health(100.0f);

    this->add_status_effect(new Exploding(2, 30.0f));
    this->add_action(new DefendAction(5.0f));
}