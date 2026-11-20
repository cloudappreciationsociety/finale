#pragma once

#include <cstdint>
#include <string>

enum class CardType { Attack, Skill, Power };

struct CardData {
    std::string id;
    std::string display_name;
    std::string description;
    int32_t cost;
    std::string art;
    CardType type;
};