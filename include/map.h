#pragma once

#include <cstdint>
#include <random>
#include <vector>

#include "raylib.h"

enum class LevelType { Combat, EliteCombat, Boss, Rest, Merchant };

struct Level {
    LevelType type = LevelType::Combat;

    uint32_t row = 0;
    uint32_t col = 0;

    // Where the level sits on the map screen as fractions of screen size
    Vector2 position = {0.0f, 0.0f};

    std::vector<Level*> adj_levels; // The levels you can go to from here
};

// TODO: https://www.reddit.com/r/slaythespire/comments/ndqweh/i_have_reverseengineered_map_generation_algorithm/?share_id=i-ibLDHNZrlNC1fb0dlRX&utm_medium=ios_app&utm_name=ioscss&utm_source=share&utm_term=1

class Map {
public:
    static constexpr uint32_t LEVEL_COUNT = 10;

private:
    std::mt19937 m_random_gen;

public:
    std::vector<Level*> m_levels; // In order, first to last
    uint32_t m_next_index = 0; // The level the player plays next

public:
    Map();
    ~Map();

    Map(const Map&) = delete;
    Map& operator=(const Map&) = delete;

    void generate();
    void reset();
    const Level* get_next_level() const;
    void advance();

    bool is_complete() const {
        return m_next_index >= m_levels.size();
    }
};