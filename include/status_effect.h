#pragma once

#include <cstdint>
#include <string>

struct StatusEffectData {
    std::string m_display_name;
};

class StatusEffect {
public:
    static constexpr int32_t INFINITE_TURNS = -1;

public:
    int32_t m_turns_remaining;

public:
    StatusEffect();
};