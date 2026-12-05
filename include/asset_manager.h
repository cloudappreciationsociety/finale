#pragma once

#include <iostream>
#include <memory>
#include <unordered_map>

#include "texture.h"

class AssetManager {
public:
    std::unordered_map<std::string, std::unique_ptr<TextureAsset>> m_textures;
    std::unordered_map<std::string, Font> m_fonts;

    std::unordered_map<std::string, std::pair<Music, float>> m_music;
    std::unordered_map<std::string, std::pair<Sound, float>> m_sounds;

public:
    static AssetManager& get() {
        static AssetManager instance;
        return instance;
    }

    AssetManager(const AssetManager&) = delete;
    AssetManager& operator=(const AssetManager&) = delete;

    void load_font(const std::string& font_name, const std::string& font_file_path);
    bool load_textures(const std::string& manifest_file_path);
    bool load_audio(const std::string& manifest_file_path);
    void shutdown();

    const TextureAsset* get_texture(const std::string& alias) const {
        if (m_textures.count(alias) == 0) {
            std::cerr << "Texture '" << alias << "' does not exist.\n";
            std::exit(EXIT_FAILURE);
        }

        return m_textures.at(alias).get();
    }

    const Font& get_font(const std::string& alias) const {
        return m_fonts.at(alias);
    }

    const std::pair<Music, float>& get_music(const std::string& alias) const {
        return m_music.at(alias);
    }

    const Sound& get_sound(const std::string& alias) const {
        return m_sounds.at(alias).first;
    }

private:
    AssetManager() = default;
    ~AssetManager() = default;
};