#pragma once

#include <unordered_map>
#include <vector>

#include "asset_manager.h"

class Audio {
private:
    static constexpr size_t SOUND_POOL_SIZE = 15;

private:
    std::unordered_map<std::string, std::vector<Sound>> m_sound_pools;

    std::string m_active_music = "";

public:
    static Audio& get();

    void load_sounds(const std::unordered_map<std::string, std::pair<Sound, float>>& sounds);

    void play_music(const std::string& alias);
    void play_sound(const std::string& alias);

    void stop_active_music();

    void update();
    void shutdown();

private:
    Audio() = default;
    ~Audio() = default;
};