#include "room.h"

#include <nlohmann/json.hpp>

#include <fstream>
#include <iostream>
#include <random>
#include <stdexcept>

#include "asset_manager.h"
#include "enemy.h"

using json = nlohmann::json;

std::unordered_map<std::string, Room> Room::definitions;

static RoomType parse_room_type(const std::string& name) {
    static const std::unordered_map<std::string, RoomType> TYPES = {
        {"normal", RoomType::Normal},
        {"elite", RoomType::Elite},
        {"boss", RoomType::Boss},
    };

    auto it = TYPES.find(name);
    if (it == TYPES.end()) {
        throw std::runtime_error("Unknown room type '" + name + "'");
    }
    return it->second;
}

static EnemySpawn build_spawn(const json& data) {
    EnemySpawn spawn;

    spawn.enemy_id = data.at("enemy").get<std::string>();
    if (!Enemy::has_definition(spawn.enemy_id)) {
        throw std::runtime_error("Unknown enemy '" + spawn.enemy_id + "'");
    }

    spawn.health = data.value("health", 0.0f);
    spawn.starting_action = data.value("starting_action", static_cast<size_t>(0));

    const json& position = data.at("position");
    spawn.position = {position.at(0).get<float>(), position.at(1).get<float>()};

    return spawn;
}

static Room build_room(const std::string& id, const json& data) {
    Room room;

    room.id = id;
    room.type = parse_room_type(data.value("type", "normal"));
    room.bg_texture = data.at("bg").get<std::string>();

    if (AssetManager::get().m_textures.count(room.bg_texture) == 0) {
        throw std::runtime_error("texture '" + room.bg_texture + "' does not exist");
    }

    for (const json& spawn : data.at("enemies")) {
        room.spawns.push_back(build_spawn(spawn));
    }

    if (room.spawns.empty()) {
        throw std::runtime_error("a room needs at least one enemy");
    }

    return room;
}

bool Room::load_definitions(const std::string& path) {
    std::ifstream file(path);
    if (!file.is_open()) {
        std::cerr << "Unable to open room data file '" << path << "'.\n";
        return false;
    }

    try {
        const json data = json::parse(file);
        bool all_loaded = true;

        for (auto it = data.begin(); it != data.end(); ++it) {
            try {
                Room::definitions[it.key()] = build_room(it.key(), it.value());
            } catch (const std::exception& e) {
                std::cerr << "Failed to load room '" << it.key() << "': " << e.what() << '\n';
                all_loaded = false;
            }
        }

        return all_loaded;
    } catch (const std::exception& e) {
        std::cerr << "Room JSON error: " << e.what() << '\n';
        return false;
    }
}

std::string Room::get_random_id(RoomType type) {
    static std::mt19937 gen((std::random_device {}()));

    std::vector<std::string> ids;
    for (const auto& entry : Room::definitions) {
        if (entry.second.type == type) {
            ids.push_back(entry.first);
        }
    }

    if (ids.empty()) {
        return "";
    }

    std::uniform_int_distribution<size_t> dist(0, ids.size() - 1);
    return ids[dist(gen)];
}

const Room* Room::find(const std::string& id) {
    auto it = Room::definitions.find(id);
    return (it != Room::definitions.end()) ? &it->second : nullptr;
}
