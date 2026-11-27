#pragma once

#include <cstddef>
#include <cstdint>
#include <map>
#include <memory>
#include <string>
#include <vector>

#include "raylib.h"

enum class TextureType { Single, Sheet };

// Entites do not own but are rather assigned textures.
// TextureAsset is responsible for loading and unloading raylib textures.
//
// An asset is backed by one or more PNGs ("sources"), so game code only ever
// deals with one handle no matter how the art was packed on disk:
//
//   - a plain sprite             one source
//   - a sprite sheet             one source, split into a grid of cells
//   - several animations in one  one source, with a clip per animation
//   - one PNG per animation      one source per clip
//
// A clip is a named, ordered list of cells to play from one of the sources.
class TextureAsset {
public:
    static constexpr float DEFAULT_FPS = 14.0f;

    // Represents a PNG
    struct Source {
        std::string path;
        Texture2D texture = {};
        Vector2 dimensions = {1.0f, 1.0f}; // (x: col, y: row). A non-sheet source is [1, 1].
    };

    struct Animation {
        size_t source = 0; // Index of the source this clip plays from
        std::vector<int32_t> frames; // Cell indices within that source PNG
        float fps = DEFAULT_FPS;
        bool loop = true;
    };

private:
    const std::string m_alias;
    std::vector<Source> m_sources; // Source 0 is the main one (default_animation)
    std::string m_default_animation;

public:
    TextureType m_type = TextureType::Single;
    std::map<std::string, Animation> m_animations;

public:
    explicit TextureAsset(const std::string& alias);
    TextureAsset(const std::string& alias, const std::string& path_to_texture);
    ~TextureAsset();

    TextureAsset(const TextureAsset&) = delete;
    TextureAsset& operator=(const TextureAsset&) = delete;

    size_t add_source(const std::string& path_to_texture, Vector2 dimensions = {1.0f, 1.0f});

    void add_animation(
        const std::string& name,
        size_t source,
        const std::vector<int32_t>& frames,
        float fps = DEFAULT_FPS,
        bool loop = true
    );

    void set_default_animation(const std::string& animation_name) {
        m_default_animation = animation_name;
    }

    // Every cell of a source in order: 0, 1, ..., cols * rows - 1
    std::vector<int32_t> get_all_frames(size_t source) const;

    const Animation* find_animation(const std::string& animation_name) const;

    // The cell `index` of source 0 / of a given source, as a rectangle in pixels.
    Rectangle get_texture_area(int32_t index) const;
    Rectangle get_texture_area(size_t source, int32_t index) const;

    const std::string& get_alias() const {
        return m_alias;
    }

    const std::string& get_default_animation() const {
        return m_default_animation;
    }

    size_t get_source_count() const {
        return m_sources.size();
    }

    // These default to the primary source
    const Texture2D& get_texture_2d(size_t source = 0) const {
        return m_sources.at(source).texture;
    }

    Vector2 get_dimensions(size_t source = 0) const {
        return m_sources.at(source).dimensions;
    }

    int32_t get_width(size_t source = 0) const {
        return m_sources.at(source).texture.width;
    }

    int32_t get_height(size_t source = 0) const {
        return m_sources.at(source).texture.height;
    }

    bool has_animations() const {
        return !m_animations.empty();
    }
};

class TextureAnimator {
public:
    std::string m_animation_name;
    const TextureAsset::Animation* m_animation = nullptr;
    int32_t m_current_frame_index = 0;
    float m_frame_speed = TextureAsset::DEFAULT_FPS;
    float m_animation_time = 0.0f;
    bool m_is_finished = false; // When a non-looping animation reaches its last frame

public:
    TextureAnimator() = default;

    void load(const std::string& animation_name, const TextureAsset::Animation& animation);
    void restart();
    void animate(float delta_time);

    bool is_loaded() const {
        return m_animation != nullptr && !m_animation->frames.empty();
    }

    bool is_finished() const {
        return m_is_finished;
    }

    // Which PNG and which cell to draw right now
    size_t get_source() const {
        return m_animation->source;
    }

    int32_t get_frame() const {
        return m_animation->frames[m_current_frame_index];
    }

    // Make one animation cycle take `duration` seconds
    void set_duration(float duration) {
        if (this->is_loaded() && duration > 0.0f) {
            m_frame_speed = static_cast<float>(m_animation->frames.size()) / duration;
        }
    }
};

class TextureInstance {
public:
    const TextureAsset* m_asset = nullptr;

    Vector2 m_uv_origin = {0.0f, 0.0f};
    Vector2 m_uv_size = {1.0f, 1.0f};
    Color m_tint = WHITE;

    Vector2 m_position = {0.0f, 0.0f};
    Vector2 m_size = {200.0f, 200.0f};
    float m_rotation = 0.0f;

    int32_t m_frame_index = 0;

    // For animations
    bool m_can_animate = false;
    std::string m_current_animation;
    TextureAnimator m_animator;

    bool m_is_flipped_x = false;

public:
    TextureInstance() = default;
    TextureInstance(const TextureAsset* asset);

    void load_asset(const TextureAsset* asset);

    void set_animation(const std::string& animation_name);
    void restart_animation();
    void render() const;
    void animate(float delta_time);

    bool is_loaded() const {
        return m_asset != nullptr;
    }

    bool is_animating() const {
        return !m_current_animation.empty();
    }

    Vector2 get_corner_top_right() const {
        return {m_position.x + m_size.x * 0.5f, m_position.y - m_size.y * 0.5f};
    }
};