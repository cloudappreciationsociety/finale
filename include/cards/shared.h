#pragma once

#include <nlohmann/json.hpp>

#include <cstdint>
#include <string>

#include "enemy.h"

enum class CardType { Attack, Skill, Power };
enum class CardElement { Neutral, Fire, Ice };

struct CardDefinition {
    std::string id;

    int32_t cost;
    std::string display_name;
    std::string art;
    std::string description;
    CardType type;
    CardElement element;

    nlohmann::json properties;
};

using CardEffectFunction = void (*)(Enemy*);