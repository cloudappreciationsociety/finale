#include "texture.h"

#include <iostream>

/**
 * @brief Calculates and returns the UV coordinates and dimensions of a
 * rectangle slice from a texture based on the given index, number of rows, and
 * number of columns.
 *
 * @param texture a pointer to a `Texture2D` struct, contains information about
 * a 2D texture such as its width and height.
 * @param index represents the index of the specific slice within a texture
 * atlas. Each slice is a sub-image within the texture atlas that contains
 * multiple images arranged in rows and columns.
 * @param cols represents the number of columns in a grid layout. It is used in
 * the `get_uv_rectangle` function to calculate the UV coordinates for a specific
 * index within the grid.
 * @param rows represents the number of rows in which the texture is divided.
 * This parameter is used to calculate the vertical position of the texture
 * slice based on the index provided.
 *
 * @return a `Rectangle` struct that represents a portion of a texture based on
 * the provided parameters. The `Rectangle` struct contains the top-left
 * x-coordinate, top-left y-coordinate, width, and height of the specified
 * portion of the texture.
 */
static Rectangle get_uv_rectangle(const Texture2D* texture, int index, int cols, int rows) {
    float u_coord = static_cast<float>(index % cols) / static_cast<float>(cols);
    u_coord *= texture->width;

    float v_coord = static_cast<float>(index / cols) / static_cast<float>(rows);
    v_coord *= texture->height;

    float slice_width = texture->width / static_cast<float>(cols);
    float slice_height = texture->height / static_cast<float>(rows);

    return {
        u_coord, // top-left x-coord
        v_coord, // top-left y-coord
        slice_width, // width of slice
        slice_height // height of slice
    };
}

// ============================================================================
// TextureAsset
// ============================================================================

TextureAsset::TextureAsset(const std::string& alias) : m_alias(alias) {}

TextureAsset::TextureAsset(const std::string& alias, const std::string& path_to_texture) :
    TextureAsset(alias) {
    this->add_source(path_to_texture);
}

TextureAsset::~TextureAsset() {
    for (Source& source : m_sources) {
        UnloadTexture(source.texture);
    }
}

size_t TextureAsset::add_source(const std::string& path_to_texture, Vector2 dimensions) {
    // Several clips can share one PNG; only load it once.
    for (size_t i = 0; i < m_sources.size(); ++i) {
        const Source& existing = m_sources[i];

        if (existing.path == path_to_texture && existing.dimensions.x == dimensions.x
            && existing.dimensions.y == dimensions.y) {
            return i;
        }
    }

    Source source;
    source.path = path_to_texture;
    source.texture = LoadTexture(path_to_texture.c_str());
    source.dimensions = dimensions;
    m_sources.push_back(source);

    return m_sources.size() - 1;
}

void TextureAsset::add_animation(
    const std::string& name,
    size_t source,
    const std::vector<int32_t>& frames,
    float fps,
    bool loop
) {
    Animation anim;
    anim.source = source;
    anim.frames = frames;
    anim.fps = fps;
    anim.loop = loop;

    m_animations[name] = anim;
}

std::vector<int32_t> TextureAsset::get_all_frames(size_t source) const {
    Vector2 dimensions = m_sources.at(source).dimensions;
    int32_t total_frames = static_cast<int32_t>(dimensions.x * dimensions.y);

    std::vector<int32_t> frames;
    frames.reserve(total_frames);

    for (int32_t i = 0; i < total_frames; ++i) {
        frames.push_back(i);
    }

    return frames;
}

const TextureAsset::Animation*
TextureAsset::find_animation(const std::string& animation_name) const {
    auto it = m_animations.find(animation_name);

    return (it == m_animations.end()) ? nullptr : &it->second;
}

Vector2 TextureAsset::get_frame_size(size_t source) const {
    const Source& image = m_sources.at(source);

    return {
        static_cast<float>(image.texture.width) / image.dimensions.x,
        static_cast<float>(image.texture.height) / image.dimensions.y
    };
}

Rectangle TextureAsset::get_texture_area(int32_t index) const {
    return this->get_texture_area(0, index);
}

Rectangle TextureAsset::get_texture_area(size_t source, int32_t index) const {
    const Source& image = m_sources.at(source);

    return get_uv_rectangle(&image.texture, index, image.dimensions.x, image.dimensions.y);
}

// ============================================================================
// TextureAnimator
// ============================================================================

void TextureAnimator::load(
    const std::string& animation_name,
    const TextureAsset::Animation& animation
) {
    m_animation_name = animation_name;
    m_animation = &animation;
    m_frame_speed = animation.fps;

    this->restart();
}

void TextureAnimator::restart() {
    m_current_frame_index = 0;
    m_animation_time = 0.0f;
    m_is_finished = false;
}

void TextureAnimator::animate(float delta_time) {
    if (!this->is_loaded() || m_is_finished || m_frame_speed <= 0.0f) {
        return;
    }

    m_animation_time += delta_time;
    const float seconds_per_frame = 1.0f / m_frame_speed;

    while (m_animation_time >= seconds_per_frame) {
        m_animation_time -= seconds_per_frame;

        const int32_t last_frame = static_cast<int32_t>(m_animation->frames.size()) - 1;

        if (m_current_frame_index < last_frame) {
            ++m_current_frame_index;
        } else if (m_animation->loop) { // Back to 0 if looping
            m_current_frame_index = 0;
        } else {
            m_is_finished = true;
            m_animation_time = 0.0f;
            return;
        }
    }
}

// ============================================================================
// TextureInstance
// ============================================================================

TextureInstance::TextureInstance(const TextureAsset* asset) {
    this->load_asset(asset);
}

void TextureInstance::load_asset(const TextureAsset* asset) {
    m_asset = asset;

    if (m_asset == nullptr) {
        return;
    }

    // Clear the animator
    m_animator = TextureAnimator();
    m_current_animation.clear();

    // Unnecessary as this gets computed by TextureAsset::get_texture_area anyway
    if (m_asset->m_type == TextureType::Sheet) {
        Vector2 dimensions = asset->get_dimensions();
        m_uv_size.x /= dimensions.x;
        m_uv_size.y /= dimensions.y;
    }

    m_can_animate = asset->has_animations();

    if (!asset->get_default_animation().empty()) {
        this->set_animation(asset->get_default_animation());
    }

    m_size = this->get_natural_size();
}

Vector2 TextureInstance::get_natural_size() const {
    if (m_asset == nullptr || m_asset->get_source_count() == 0) {
        return {0.0f, 0.0f};
    }

    // The default animation may play from a different PNG than source 0
    const size_t source = m_animator.is_loaded() ? m_animator.get_source() : 0;
    return m_asset->get_frame_size(source);
}

void TextureInstance::set_scale(float scale) {
    const Vector2 natural = this->get_natural_size();
    m_size = {natural.x * scale, natural.y * scale};
}

void TextureInstance::set_animation(const std::string& animation_name) {
    if (animation_name == m_current_animation) {
        return;
    }

    const TextureAsset::Animation* anim =
        (m_asset != nullptr) ? m_asset->find_animation(animation_name) : nullptr;

    if (anim == nullptr) {
        std::cerr << "Texture '"
                  << (m_asset != nullptr ? m_asset->get_alias() : std::string("<none>"))
                  << "' has no animation '" << animation_name << "'\n";
        return;
    }

    m_current_animation = animation_name;
    m_animator.load(animation_name, *anim);
}

void TextureInstance::restart_animation() {
    m_animator.restart();
}

void TextureInstance::render() const {
    if (m_asset == nullptr) {
        return;
    }

    size_t source = 0;
    Rectangle texture_area;

    if (m_can_animate && m_animator.is_loaded()) {
        // Playing animation: get current cell
        source = m_animator.get_source();
        texture_area = m_asset->get_texture_area(source, m_animator.get_frame());
    } else if (m_asset->m_type == TextureType::Sheet) {
        // Not animating: render the user-provided frame
        texture_area = m_asset->get_texture_area(m_frame_index);
    } else {
        const Texture2D& texture = m_asset->get_texture_2d();

        texture_area = {
            m_uv_origin.x * texture.width,
            m_uv_origin.y * texture.height,
            m_uv_size.x * texture.width,
            m_uv_size.y * texture.height
        };
    }

    // Mirror texture along the y-axis for left/right-facing textures
    if (m_is_flipped_x) {
        texture_area.width = -texture_area.width;
    }

    Rectangle destination_area =
        {m_position.x, m_position.y, static_cast<float>(m_size.x), static_cast<float>(m_size.y)};

    // Origin inside the source texture (centre of the texture)
    Vector2 origin_offset = {
        static_cast<float>(m_size.x) / 2.0f,
        static_cast<float>(m_size.y) / 2.0f
    };

    DrawTexturePro(
        m_asset->get_texture_2d(source),
        texture_area,
        destination_area,
        origin_offset,
        m_rotation,
        m_tint
    );
}

void TextureInstance::animate(float delta_time) {
    if (!m_can_animate) {
        return;
    }

    m_animator.animate(delta_time);
}