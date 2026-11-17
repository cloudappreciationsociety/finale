#pragma once

#include <cstdint>
#include <map>
#include <memory>
#include <string>
#include <vector>

#include "raylib.h"

enum class TextureType { Single, Sheet };

// Entites do not own but are rather assigned textures.
// TextureAsset is responsible for loading and unloading raylib textures.
class TextureAsset {
private:
    Texture2D m_texture; // Immutable once loaded
    const std::string m_alias;

public:
    TextureType m_type = TextureType::Single;
    Vector2 m_sprite_sheet_dimensions;
    std::map<std::string, std::vector<int32_t>> m_animation_sprite_sheet_frames;

public:
    TextureAsset(const std::string& alias, const std::string& path_to_texture);
    ~TextureAsset();

    void generate_default_animation();
    Rectangle get_texture_area(int32_t index) const;

    const Texture2D& get_texture_2d() const {
        return m_texture;
    }

    int32_t get_width() const {
        return m_texture.width;
    }

    int32_t get_height() const {
        return m_texture.height;
    }
};

class TextureAnimation {
private:
    static constexpr uint32_t DEFAULT_FRAME_SPEED = 14;

public:
    std::string m_current_animation;
    int32_t m_current_frame_index = 0;
    uint32_t m_frame_speed = TextureAnimation::DEFAULT_FRAME_SPEED;
    float m_animation_time = 0.0f;
    const std::vector<int32_t>* m_animation_frames = nullptr;

public:
    TextureAnimation() = default;

    void load(const std::string& animation_name, const std::vector<int32_t>& frames);
    void animate(float delta_time);

    bool is_loaded() const {
        return !m_current_animation.empty() && m_animation_frames != nullptr;
    }

    void set_duration(float duration) {
        m_frame_speed = static_cast<uint32_t>(m_animation_frames->size() / duration);
    }
};

class TextureInstance {
public:
    const TextureAsset* m_asset = nullptr;

    Vector2 m_uv_origin = {0.0f, 0.0f};
    Vector2 m_uv_size;
    Color m_tint = WHITE;

    int32_t m_frame_index = 0;

    // For animations
    bool m_is_animating = false;
    std::string m_current_animation;
    TextureAnimation m_animation;

    bool m_is_flipped_x = false;

public:
    TextureInstance() = default;
    TextureInstance(const TextureAsset* asset);

    void load_asset(const TextureAsset* asset);
    void set_animation(const std::string& animation_name);
    void render(Rectangle destination, Vector2 origin, float angle) const;
    void animate(float delta_time);

    bool is_loaded() const {
        return m_asset != nullptr;
    }
};