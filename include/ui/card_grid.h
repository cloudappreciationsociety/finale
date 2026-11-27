#pragma once

#include "cards/card.h"

namespace ui {

class CardGrid {
public:
    CardGrid(const std::vector<Card*>& decks);

    void render() const;
};

} // namespace ui
