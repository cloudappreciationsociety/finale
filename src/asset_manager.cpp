#include "asset_manager.h"

#include <nlohmann/json.hpp>

#include <fstream>
#include <iostream>

bool AssetManager::load_textures(const std::string& manifest_file_path) {
    std::ifstream file(manifest_file_path);

    if (!file.is_open()) {
        std::cerr << "Unable to open texture manifest file.\n";
        return false;
    }

    using json = nlohmann::json;

    try {
        json data = json::parse(file);

        for (auto& item : data.items()) {
            std::string texture_alias = item.key();
            json texture_data = item.value();

            std::string texture_path =
                "assets/textures/" + texture_data.at("path").get<std::string>();
            std::string texture_type = texture_data.value("type", "single");

            auto asset =
                std::unique_ptr<TextureAsset>(new TextureAsset(texture_alias, texture_path));

            if (texture_type == "sheet") {}

            m_textures.emplace(texture_alias, std::move(asset));
        }

        return true;

    } catch (const json::parse_error& e) {
        std::cerr << "JSON syntax error: " << e.what() << '\n';
        return false;
    } catch (const json::exception& e) {
        std::cerr << "JSON access/type error: " << e.what() << '\n';
        return false;
    }
}

bool AssetManager::load_audio(const std::string& manifest_file_path) {
    std::ifstream file(manifest_file_path);

    if (!file.is_open()) {
        std::cerr << "Unable to open texture manifest file.\n";
        return false;
    }

    using json = nlohmann::json;

    try {
        json data = json::parse(file);

        for (auto& item : data.items()) {
            std::string audio_alias = item.key();
            json audio_data = item.value();

            std::string audio_path = "assets/audio/" + audio_data.at("path").get<std::string>();
        }

        return true;

    } catch (const json::parse_error& e) {
        std::cerr << "JSON syntax error: " << e.what() << '\n';
        return false;
    } catch (const json::exception& e) {
        std::cerr << "JSON access/type error: " << e.what() << '\n';
        return false;
    }
}

void AssetManager::shutdown() {}