#pragma once

#include "player.h"
#include "ui/icon.h"

namespace ui {

class Topbar {
public:
    Player* m_player = nullptr;
    mutable ui::Icon m_health_icon;
    mutable ui::Icon m_gold_icon;

public:
    Topbar(Player* player);

    void render() const;
};

} // namespace ui