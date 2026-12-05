#include "enemy.h"

#include <fstream>
#include <iostream>
#include <stdexcept>

#include "asset_manager.h"
#include "effects/effect_player.h"
#include "raymath.h"
#include "status_effect.h"

using json = nlohmann::json;

std::unordered_map<std::string, EnemyDefinition> Enemy::definitions;

static Color parse_color(const json& data) {
    return Color {
        data.at(0).get<unsigned char>(),
        data.at(1).get<unsigned char>(),
        data.at(2).get<unsigned char>(),
        (data.size() == 4) ? data.at(3).get<unsigned char>() : static_cast<unsigned char>(255)
    };
}

static EnemyDefinition build_enemy_def(const std::string& id, const json& data) {
    EnemyDefinition def;

    def.id = id;
    def.display_name = data.value("display_name", id);
    def.texture = data.at("texture").get<std::string>();
    def.health = data.at("health").get<float>();
    def.scale = data.value("scale", 1.0f);
    def.flip_x = data.value("flip_x", false);

    if (data.contains("tint")) {
        def.tint = parse_color(data.at("tint"));
    }

    // Checked here so a typo fails at startup instead of when the enemy spawns
    if (AssetManager::get().m_textures.count(def.texture) == 0) {
        throw std::runtime_error("texture '" + def.texture + "' does not exist");
    }

    if (data.contains("status_effects")) {
        for (const json& spec : data.at("status_effects")) {
            std::unique_ptr<StatusEffect> probe(StatusEffect::from_json(spec));
            def.status_effects.push_back(spec);
        }
    }

    for (const json& action : data.at("actions")) {
        def.actions.push_back(Action::from_json(action));
    }

    if (def.actions.empty()) {
        throw std::runtime_error("an enemy needs at least one action");
    }

    return def;
}

bool Enemy::load_definitions(const std::string& path) {
    std::ifstream file(path);
    if (!file.is_open()) {
        std::cerr << "Unable to open enemy data file '" << path << "'.\n";
        return false;
    }

    try {
        const json data = json::parse(file);
        bool all_loaded = true;

        for (auto it = data.begin(); it != data.end(); ++it) {
            try {
                Enemy::definitions[it.key()] = build_enemy_def(it.key(), it.value());
            } catch (const std::exception& e) {
                std::cerr << "Failed to load enemy '" << it.key() << "': " << e.what() << '\n';
                all_loaded = false;
            }
        }

        return all_loaded;
    } catch (const std::exception& e) {
        std::cerr << "Enemy JSON error: " << e.what() << '\n';
        return false;
    }
}

bool Enemy::has_definition(const std::string& id) {
    return Enemy::definitions.count(id) > 0;
}

Enemy* Enemy::create(const std::string& id) {
    auto it = Enemy::definitions.find(id);
    if (it == Enemy::definitions.end()) {
        std::cerr << "Unknown enemy '" << id << "'.\n";
        return nullptr;
    }

    const EnemyDefinition& def = it->second;

    Enemy* enemy = new Enemy(AssetManager::get().get_texture(def.texture));

    enemy->m_definition_id = def.id;
    enemy->m_display_name = def.display_name;
    enemy->m_size = Vector2Scale(enemy->m_size, def.scale);
    enemy->m_texture.m_tint = def.tint;
    enemy->m_texture.m_is_flipped_x = def.flip_x;
    enemy->m_actions = def.actions;
    enemy->reset_health(def.health);

    for (const json& spec : def.status_effects) {
        enemy->add_status_effect(StatusEffect::from_json(spec));
    }

    return enemy;
}

// ============================================================================
// Enemy
// ============================================================================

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
