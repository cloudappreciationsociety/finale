#include "enemy.h"

#include "asset_manager.h"

Enemy* Enemy::from_type(Enemy::Type type) {
    Enemy* enemy = nullptr;

    switch (type) {
        case (Enemy::Type::Skeleton): {
            enemy = new Skeleton;
        }

        default:
            break;
    }

    return enemy;
}

void Enemy::render_ui() const {
    if (!this->should_render()) {
        return;
    }

    Actor::render_ui();

    // Render intent
}

// ============================================================================
// Skeleton
// ============================================================================

Skeleton::Skeleton() : Enemy(AssetManager::get().get_texture("skeleton")) {
    this->reset_health(50.0f);

    // Face right
    m_texture.m_is_flipped_x = true;
}

void Skeleton::take_turn() {}