#include "enemy.h"

#include "asset_manager.h"
#include "ui/icon.h"
#include "ui/ui.h"

static void render_intent(const Intent& intent, const Vector2& position, const Vector2& size) {
    static std::unordered_map<Intent::Type, std::string> INTENT_ICONS = {
        {Intent::Type::None, "i_intent_none"},
        {Intent::Type::Attack, "i_intent_attack"},
        {Intent::Type::Defend, "i_intent_defend"},
        {Intent::Type::Buff, "i_intent_buff"},
        {Intent::Type::Debuff, "i_intent_debuff"},
    };

    ui::Icon icon;
    icon.set_texture(INTENT_ICONS.at(intent.type))
        .set_position({position.x, position.y - (size.y / 2.0f) - 25.0f})
        .set_size({50.0f, 50.0f});

    // Render attack value
    if (intent.type == Intent::Type::Attack) {
        icon.m_text_offset = {0.45f, 0.45f};
        icon.m_text = TextFormat("%i", static_cast<int>(intent.value));
        icon.m_font_size = 32;
    }

    icon.render();
}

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

void Enemy::take_turn() {
    this->perform_intent();
    this->choose_intent();
    this->advance_cycle();
}

void Enemy::perform_intent() {
    switch (m_intent.type) {
        case (Intent::Type::Attack): {
            if (m_target != nullptr) {
                m_target->take_damage(m_intent.value);
            }

            break;
        }

        case (Intent::Type::Defend): {
            this->gain_defense(m_intent.value);
            break;
        }

        default:
            break;
    }
}

void Enemy::render_ui() const {
    if (!this->should_render()) {
        return;
    }

    Actor::render_ui();

    render_intent(m_intent, m_position, m_size);
}

// ============================================================================
// Skeleton
// ============================================================================

Skeleton::Skeleton() : Enemy(AssetManager::get().get_texture("skeleton")) {
    this->reset_health(50.0f);

    m_texture.m_is_flipped_x = true; // Face right
    m_cycle_size = 2; // Two actions

    this->choose_intent();
}

void Skeleton::choose_intent() {
    if (m_cycle_index == 0) {
        m_intent.type = Intent::Type::Attack;
        m_intent.value = 6.0f;
    } else if (m_cycle_index == 1) {
        m_intent.type = Intent::Type::Defend;
        m_intent.value = 10.0f;
    }
}
