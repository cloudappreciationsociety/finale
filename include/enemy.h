#pragma once

#include <nlohmann/json.hpp>

#include <cstddef>
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

#include "action.h"
#include "actor.h"

struct EnemyDefinition {
    std::string id;
    std::string display_name;
    std::string texture;
    float health = 1.0f; // Default, overriden by room
    float scale = 1.0f; // Multiplies the default entity size
    Color tint = WHITE;
    bool flip_x = false;

    std::vector<nlohmann::json> status_effects; // Applied when spawned
    std::vector<std::shared_ptr<const Action>> actions; // Cycled through, one per turn
};

class Enemy: public Actor {
public:
    static std::unordered_map<std::string, EnemyDefinition> definitions;

public:
    std::string m_definition_id;
    Actor* m_target = nullptr;
    std::vector<std::shared_ptr<const Action>> m_actions;
    size_t m_cycle_index = 0; // The action performed next
    bool m_completed_turn = false;

private:
    std::vector<ui::Tooltip> get_tooltips() const override;

public:
    static bool load_definitions(const std::string& path);
    static bool has_definition(const std::string& id);

    static Enemy* create(const std::string& id);

    using Actor::Actor;

    void on_combat_start();
    void on_end_of_turn() override;
    const Action* get_current_action() const;
    Intent get_intent() const;
    virtual void take_turn();
    void render_ui() const override;
};
