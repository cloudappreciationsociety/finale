#include "asset_manager.h"

#include <nlohmann/json.hpp>

#include <fstream>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <string>
#include <vector>

using json = nlohmann::json;

static const std::string TEXTURE_DIRECTORY = "assets/textures/";
static const std::string AUDIO_DIRECTORY = "assets/audio/";

static constexpr size_t NO_SOURCE = static_cast<size_t>(-1);

static Vector2 parse_dimensions(const json& value) {
    return {value.at(0).get<float>(), value.at(1).get<float>()};
}

// "all" means every cell of the source in order. Otherwise it's an array of cell indices.
static std::vector<int32_t> parse_frames(
    const json& spec,
    const TextureAsset& asset,
    size_t source,
    const std::string& animation_name
) {
    if (spec.is_string()) {
        const std::string mode = spec.get<std::string>();

        if (mode == "all") {
            return asset.get_all_frames(source);
        }

        throw std::runtime_error(
            "Animation '" + animation_name + "': frames must be 'all' or an array, not '" + mode
            + "'"
        );
    }

    return spec.get<std::vector<int32_t>>();
}

/*
    Animation format:

    Either:
    {
        "path": "...",
        "animations": {
            "a": "all" | [...],
        }
    }

    or 
    {
        "animations": {
            "a": {
                "path": "...",
                "dimensions": [x, y],
                "frames": "all" | [...],
                "fps": n,
                "loop": true | false
            }
        }
    }

    Defaults are fps = 14, loop = true, frames = "all"

*/
static void add_animation(
    TextureAsset& asset,
    const std::string& animation_name,
    const json& value,
    size_t fallback_source
) {
    size_t source = fallback_source;
    json frame_spec = "all";
    float fps = TextureAsset::DEFAULT_FPS;
    bool loop = true;

    if (value.is_object()) {
        if (value.contains("path")) {
            Vector2 dimensions = {1.0f, 1.0f}; // a single-frame PNG needs no dimensions
            if (value.contains("dimensions")) {
                dimensions = parse_dimensions(value.at("dimensions"));
            }

            source = asset.add_source(
                TEXTURE_DIRECTORY + value.at("path").get<std::string>(),
                dimensions
            );
        }

        if (value.contains("frames")) {
            frame_spec = value.at("frames");
        }

        fps = value.value("fps", fps);
        loop = value.value("loop", loop);
    } else {
        frame_spec = value;
    }

    if (source == NO_SOURCE) {
        throw std::runtime_error(
            "Animation '" + animation_name
            + "' has no PNG: give it a \"path\", or give the entry a top-level \"path\""
        );
    }

    asset.add_animation(
        animation_name,
        source,
        parse_frames(frame_spec, asset, source, animation_name),
        fps,
        loop
    );
}

static std::unique_ptr<TextureAsset>
build_texture_asset(const std::string& alias, const json& data) {
    const std::string type = data.value("type", "single");

    std::unique_ptr<TextureAsset> asset(new TextureAsset(alias));

    if (type == "single") {
        asset->add_source(TEXTURE_DIRECTORY + data.at("path").get<std::string>());
        return asset;
    }

    if (type != "sheet") {
        throw std::runtime_error(
            "Unknown texture type '" + type + "' (expected 'single' or 'sheet')"
        );
    }

    asset->m_type = TextureType::Sheet;

    // The entry's own PNG is optional.
    // But when present, every animation that doesn't specify a PNG plays from it.
    size_t main_source = NO_SOURCE;
    if (data.contains("path")) {
        main_source = asset->add_source(
            TEXTURE_DIRECTORY + data.at("path").get<std::string>(),
            parse_dimensions(data.at("dimensions"))
        );
    }

    if (data.contains("animations")) {
        const json& animations = data.at("animations");

        for (auto it = animations.begin(); it != animations.end(); ++it) {
            add_animation(*asset, it.key(), it.value(), main_source);
        }
    }

    if (asset->get_source_count() == 0) {
        throw std::runtime_error(
            "A sheet needs a top-level 'path' or animations with paths specified"
        );
    }

    if (data.contains("default_animation")) {
        const std::string default_animation = data.at("default_animation").get<std::string>();

        if (asset->find_animation(default_animation) == nullptr) {
            throw std::runtime_error(
                "Default animation '" + default_animation + "' does not exist"
            );
        }

        asset->set_default_animation(default_animation);
    }

    return asset;
}

void AssetManager::load_font(const std::string& font_name, const std::string& font_file_path) {
    m_fonts[font_name] = LoadFont(font_file_path.c_str());

    if (m_fonts[font_name].texture.id == 0) {
        std::cerr << "Warning: Font '" << font_file_path
                  << "' failed to load. Falling back to default font.\n";
        m_fonts[font_name] = GetFontDefault();
        return;
    }

    SetTextureFilter(m_fonts[font_name].texture, TEXTURE_FILTER_BILINEAR);
}

// Returns false if the manifest couldn't be read or any entry failed to load
bool AssetManager::load_textures(const std::string& manifest_file_path) {
    std::ifstream file(manifest_file_path);

    if (!file.is_open()) {
        std::cerr << "Unable to open texture manifest file.\n";
        return false;
    }

    try {
        json data = json::parse(file);
        bool all_loaded = true;

        for (auto it = data.begin(); it != data.end(); ++it) {
            const std::string texture_alias = it.key();

            try {
                m_textures.emplace(texture_alias, build_texture_asset(texture_alias, it.value()));
            } catch (const std::exception& e) {
                std::cerr << "Failed to load texture '" << texture_alias << "': " << e.what()
                          << '\n';
                all_loaded = false;
            }
        }

        return all_loaded;

    } catch (const json::parse_error& e) {
        std::cerr << "JSON syntax error: " << e.what() << '\n';
        return false;
    } catch (const json::exception& e) {
        std::cerr << "JSON error: " << e.what() << '\n';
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

            std::string audio_path = AUDIO_DIRECTORY + audio_data.at("path").get<std::string>();

            const std::string type = audio_data.value("type", "sound");
            float volume = audio_data.value("volume", 1.0f);

            if (type == "music") {
                Music music = LoadMusicStream(audio_path.c_str());
                SetMusicVolume(music, volume);

                m_music.emplace(audio_alias, music);
            } else {
                Sound sound = LoadSound(audio_path.c_str());
                SetSoundVolume(sound, volume);

                m_sounds.emplace(audio_alias, sound);
            }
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

void AssetManager::shutdown() {
    for (auto& pair : m_fonts) {
        UnloadFont(pair.second);
    }
    m_fonts.clear();

    m_textures.clear();

    for (auto& pair : m_sounds) {
        UnloadSound(pair.second);
    }
    m_sounds.clear();

    for (auto& pair : m_music) {
        UnloadMusicStream(pair.second);
    }
    m_music.clear();
}