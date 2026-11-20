#pragma once

#include <cstdint>
#include <vector>

enum class LevelType { Combat, EliteCombat, Boss, Rest, Merchant };

struct Level {
    LevelType type;
    uint32_t row;
    uint32_t col;

    std::vector<Level*> adj_levels;
};

// TODO: https://www.reddit.com/r/slaythespire/comments/ndqweh/i_have_reverseengineered_map_generation_algorithm/?share_id=i-ibLDHNZrlNC1fb0dlRX&utm_medium=ios_app&utm_name=ioscss&utm_source=share&utm_term=1
class Map {
public:
    std::vector<Level*> m_levels;
    std::vector<Level*> m_path;

public:
    Map();
    ~Map();

    const Level* get_next_level() const {
        return m_path.back();
    }
};