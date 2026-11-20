#pragma once

#include <cstdint>
#include <string>

struct StatusEffectData {
    std::string m_display_name;
};

class StatusEffect {
public:
    int32_t m_turns_remaining;

public:
    StatusEffect();
};