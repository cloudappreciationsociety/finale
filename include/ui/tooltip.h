#pragma once

#include "ui/ui.h"

namespace ui {

class Tooltip {
public:
    TextureInstance m_texture;
    std::string m_title;
    std::string m_body;

public:
    Tooltip();

    Tooltip& set_position(Vector2 center);
    Tooltip& set_size(Vector2 size);

    void render() const;
};

} // namespace ui
