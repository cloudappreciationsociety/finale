#pragma once

#include <nlohmann/json.hpp>

#include <cstdint>
#include <string>

#include "effects/base_effects.h"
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

class Deck;

struct CombatContext {
    Player* player;
    std::vector<Enemy*>* enemies;
    Deck* deck;
};

class Card;

using CardEffectFunction = std::function<void(SequenceEffect*, CombatContext*, Card*, Enemy*)>;