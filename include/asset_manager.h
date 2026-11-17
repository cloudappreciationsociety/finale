#pragma once

#include <memory>
#include <unordered_map>

#include "texture.h"

class AssetManager {
private:
    std::unordered_map<std::string, std::unique_ptr<TextureAsset>> m_textures;

public:
    static AssetManager& get() {
        static AssetManager instance;
        return instance;
    }

    AssetManager(const AssetManager&) = delete;
    AssetManager& operator=(const AssetManager&) = delete;

    bool load_textures(const std::string& manifest_file_path);
    bool load_audio(const std::string& manifest_file_path);
    void shutdown();

    const TextureAsset* get_texture(const std::string& alias) const {
        return m_textures.at(alias).get();
    }

private:
    AssetManager() = default;
    ~AssetManager() = default;
};