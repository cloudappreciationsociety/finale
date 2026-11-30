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
        case (Enemy::Type::AngrySkeleton): {
            enemy = new AngrySkeleton;
            break;
        }
        case (Enemy::Type::GiantSkeleton): {
            enemy = new GiantSkeleton;
            break;
        }
        case (Enemy::Type::BossSkeleton): {
            enemy = new BossSkeleton;
            break;
        }
        case (Enemy::Type::Mushroom): {
            enemy = new Mushroom;
            break;
        }

        default:
            break;
    }

    return enemy;
}

std::vector<ui::Tooltip> Enemy::get_tooltips() const {
    std::vector<ui::Tooltip> tooltips;

    // The intent comes first
    if (const Action* action = this->get_current_action()) {
        const Intent intent = action->get_intent(this, m_target);

        if (intent.type != Intent::Type::None) {
            tooltips.push_back(
                ui::Tooltip(intent.get_tooltip_header(), action->get_description(this, m_target))
            );
        }
    }

    // Then its status effects
    for (const ui::Tooltip& tooltip : Actor::get_tooltips()) {
        tooltips.push_back(tooltip);
    }

    return tooltips;
}

void Enemy::on_end_of_turn() {
    if (!this->is_alive()) {
        return;
    }

    Actor::on_end_of_turn();
    m_completed_turn = false; // Display intent again
}

const Action* Enemy::get_current_action() const {
    if (m_actions.empty()) {
        return nullptr;
    }

    return m_actions[m_cycle_index % m_actions.size()].get();
}

Intent Enemy::get_intent() const {
    const Action* action = this->get_current_action();

    return action ? action->get_intent(this, m_target) : Intent();
}

void Enemy::take_turn() {
    const Action* action = this->get_current_action();
    if (action == nullptr) {
        return;
    }

    action->perform(this, m_target);

    // Keep showing the previous intent until the action has fully resolved
    EffectPlayer::get().enqueue(new CallbackEffect([this]() {
        m_completed_turn = true;
        m_cycle_index = (m_cycle_index + 1) % m_actions.size();
    }));
}

void Enemy::render_ui() const {
    if (!this->should_render()) {
        return;
    }

    Actor::render_ui();

    if (this->is_alive() && !m_completed_turn) {
        this->get_intent().render(m_position, m_size);
    }
}

// ============================================================================
// Skeleton
// ============================================================================

Skeleton::Skeleton() : Enemy(AssetManager::get().get_texture("skeleton")) {
    m_texture.m_is_flipped_x = true; // Face right

    this->add_action(new AttackAction(6.0f));
    this->add_action(new DefendAction(10.0f));
}

// ============================================================================
// AngrySkeleton
// ============================================================================
AngrySkeleton::AngrySkeleton() : Enemy(AssetManager::get().get_texture("skeleton")) {
    m_size = Vector2Scale(m_size, 1.25f);
    m_texture.m_tint = RED;
    m_texture.m_is_flipped_x = true; // Face right

    this->add_action(new MultiAttackAction(3.0f, 3));
    this->add_action(new StrengthAction(2, 8.0f));
}

// ============================================================================
// GiantSkeleton
// ============================================================================
GiantSkeleton::GiantSkeleton() : Enemy(AssetManager::get().get_texture("skeleton")) {
    m_size = Vector2Scale(m_size, 1.5f);

    m_texture.m_is_flipped_x = true; // Face right

    this->add_action(new VulnAction(2, 3.0f));
    this->add_action(new AttackAction(10.0f));
    this->add_action(new AttackAction(15.0f));
    this->add_action(new DefendAction(25.0f));
    this->add_action(new MultiAttackAction(5.0f, 3));
}

// ============================================================================
// BossSkeleton
// ============================================================================
BossSkeleton::BossSkeleton() : Enemy(AssetManager::get().get_texture("skeleton")) {
    m_size = Vector2Scale(m_size, 1.8f);

    m_texture.m_is_flipped_x = true;

    this->add_action(new StrengthAction(2.0f));
    this->add_action(new MultiAttackAction(4.0f, 3));
    this->add_action(new VulnAction(4, 5.0f));
    this->add_action(new AttackAction(15.0f));
    this->add_action(new StrengthAction(2.0f, 15.0f));
}

// ============================================================================
// Bomb
// ============================================================================

Bomb::Bomb() : Enemy(AssetManager::get().get_texture("bomb")) {
    this->add_status_effect(new Exploding(3, 30.0f));
    this->add_action(new DefendAction(5.0f));
}

// ============================================================================
// Mushroom
// ============================================================================

Mushroom::Mushroom() : Enemy(AssetManager::get().get_texture("mushroom")) {
    this->add_action(new WeakAction(3, 5.0f));
    this->add_action(new VulnAction(2, 6.0f));
    this->add_action(new StrengthAction(2, 10.0f));
}