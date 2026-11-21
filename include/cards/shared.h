#pragma once

#include <nlohmann/json.hpp>

#include <cstdint>
#include <string>

#include "enemy.h"
#include "player.h"

enum class CardType { Attack, Skill, Power };
enum class CardElement { Neutral, Fire, Ice };
enum class CardTargetType { None, Single };

struct CardDefinition {
    std::string id;

    int32_t cost;
    std::string display_name;
    std::string art;
    std::string description;
    CardType type;
    CardElement element;
    CardTargetType target_type;

    nlohmann::json properties;
};

struct CombatContext {
    Player* player;
    std::vector<Enemy*>* enemies;
};

class Card;

using CardEffectFunction = void (*)(CombatContext*, Card*, Enemy*);