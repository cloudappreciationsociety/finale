#include "texture.h"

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
 * @param rows represents the number of rows in which the texture is divided.
 * This parameter is used to calculate the vertical position of the texture
 * slice based on the index provided.
 * @param cols represents the number of columns in a grid layout. It is used in
 * the `get_uv_rectangle` function to calculate the UV coordinates for a specific
 * index within the grid.
 *
 * @return a `Rectangle` struct that represents a portion of a texture based on
 * the provided parameters. The `Rectangle` struct contains the top-left
 * x-coordinate, top-left y-coordinate, width, and height of the specified
 * portion of the texture.
 */
static Rectangle get_uv_rectangle(const Texture2D* texture, int index, int rows, int cols) {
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

TextureAsset::TextureAsset(const std::string& alias, const std::string& path_to_texture) :
    m_texture(LoadTexture(path_to_texture.c_str())),
    m_alias(alias) {}

TextureAsset::~TextureAsset() {
    UnloadTexture(m_texture);
}

// The default animation cycles through each frame in order.
void TextureAsset::generate_default_animation() {
    int32_t total_frames =
        static_cast<int32_t>(m_sprite_sheet_dimensions.x * m_sprite_sheet_dimensions.y);

    for (int32_t i = 0; i < total_frames; ++i) {
        m_animation_sprite_sheet_frames[0].push_back(i);
    }
}

Rectangle TextureAsset::get_texture_area(int32_t index) const {
    return get_uv_rectangle(
        &this->get_texture_2d(),
        index,
        m_sprite_sheet_dimensions.x,
        m_sprite_sheet_dimensions.y
    );
}

void TextureAnimation::load(const std::string& animation_name, const std::vector<int32_t>& frames) {
    if (m_current_animation == animation_name) {
        return;
    }

    m_current_animation = animation_name;
    m_animation_frames = &frames;
    m_current_frame_index = 0;
    m_animation_time = 0.0f;
}

void TextureAnimation::animate(float delta_time) {
    if (!this->is_loaded()) {
        return;
    }

    m_animation_time += delta_time;
    float seconds_per_frame = 1.0f / m_frame_speed;

    if (m_animation_time >= seconds_per_frame) {
        m_animation_time = 0.0f;

        m_current_frame_index++;
        m_current_frame_index %= m_animation_frames->size();
    }
}

TextureInstance::TextureInstance(const TextureAsset* asset) {
    this->load_asset(asset);
}

void TextureInstance::load_asset(const TextureAsset* asset) {
    m_asset = asset;

    m_uv_size = {
        static_cast<float>(asset->get_texture_2d().width),
        static_cast<float>(asset->get_texture_2d().height)
    };

    // Unnecessary as this gets computed by TextureAsset::get_texture_area anyway
    if (m_asset->m_type == TextureType::Sheet) {
        m_uv_size.x /= m_asset->m_sprite_sheet_dimensions.x;
        m_uv_size.y /= m_asset->m_sprite_sheet_dimensions.y;
    }
}

void TextureInstance::set_animation(const std::string& animation_name) {
    if (animation_name == m_current_animation) {
        return;
    }

    m_animation.load(animation_name, m_asset->m_animation_sprite_sheet_frames.at(animation_name));
}

void TextureInstance::render(Rectangle destination, Vector2 origin, float angle) const {
    Rectangle texture_area;

    switch (m_asset->m_type) {
        case (TextureType::Single): {
            texture_area = {m_uv_origin.x, m_uv_origin.y, m_uv_size.x, m_uv_size.y};
            break;
        }

        case (TextureType::Sheet): {
            // Render the animation frame
            if (m_is_animating && m_animation.m_animation_frames) {
                size_t frame = static_cast<size_t>(m_animation.m_current_frame_index)
                    % m_animation.m_animation_frames->size();
                texture_area = m_asset->get_texture_area(m_animation.m_animation_frames->at(frame));
            } else { // Render the user-provided frame
                texture_area = m_asset->get_texture_area(m_frame_index);
            }

            break;
        }

        default:
            break;
    }

    // Mirror texture along the y-axis for left/right-facing textures
    if (m_is_flipped_x) {
        texture_area.width = -texture_area.width;
    }

    DrawTexturePro(m_asset->get_texture_2d(), texture_area, destination, origin, angle, m_tint);
}

void TextureInstance::animate(float delta_time) {
    if (!m_is_animating) {
        return;
    }

    m_animation.animate(delta_time);
}