#include "ui/tooltip.h"

#include "asset_manager.h"

namespace ui {

Tooltip::Tooltip() : m_texture(AssetManager::get().get_texture("ui_tooltip")) {}

Tooltip& Tooltip::set_position(Vector2 center) {
    m_texture.m_position = center;
    return *this;
}

Tooltip& Tooltip::set_size(Vector2 size) {
    m_texture.m_size = size;
    return *this;
}

void Tooltip::render() const {
    m_texture.render();
}

} // namespace ui