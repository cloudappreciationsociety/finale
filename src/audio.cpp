#include "audio.h"

Audio& Audio::get() {
    static Audio instance;
    return instance;
}

void Audio::shutdown() {
    for (auto& pair : m_sound_pools) {
        for (Sound& alias : pair.second) {
            UnloadSoundAlias(alias);
        }
    }
}

void Audio::load_sounds(const std::unordered_map<std::string, Sound>& sounds) {
    for (const auto& pair : sounds) {
        for (size_t i = 0; i < Audio::SOUND_POOL_SIZE; ++i) {
            m_sound_pools[pair.first].push_back(LoadSoundAlias(pair.second));
        }
    }
}

void Audio::play_music(const std::string& alias) {
    if (m_active_music == alias) {
        return;
    }

    this->stop_active_music();

    m_active_music = alias;
    PlayMusicStream(AssetManager::get().get_music(alias));
}

void Audio::play_sound(const std::string& alias) {
    for (size_t i = 0; i < m_sound_pools[alias].size(); ++i) {
        if (!IsSoundPlaying(m_sound_pools[alias][i])) {
            PlaySound(m_sound_pools[alias][i]);
            break;
        }
    }
}

void Audio::stop_active_music() {
    if (m_active_music.empty()) {
        return;
    }

    StopMusicStream(AssetManager::get().get_music(m_active_music));
    m_active_music.clear();
}

void Audio::update() {
    if (!m_active_music.empty()) {
        UpdateMusicStream(AssetManager::get().get_music(m_active_music));
    }
}