#pragma once

#include <cstddef>
#include <string>
#include <unordered_map>
#include <vector>

#include "raylib.h"

enum class RoomType { Normal, Elite, Boss };

struct EnemySpawn {
    std::string enemy_id; // Key in resources/enemies.json
    float health = 0.0f; // 0 means use the enemy's default
    Vector2 position = {0.5f, 0.5f}; // Fractions of screen size: (0, 0) top-left
    size_t starting_action = 0; // Index of the first action it performs
};

struct Room {
    std::string id;
    RoomType type = RoomType::Normal;
    std::string bg_texture;
    std::string bg_music;
    std::vector<EnemySpawn> spawns;

    static std::unordered_map<std::string, Room> definitions;

    static bool load_definitions(const std::string& path);

    static std::string get_random_id(RoomType type);

    static const Room* find(const std::string& id);
};
