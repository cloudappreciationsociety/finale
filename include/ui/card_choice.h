#pragma once

#include <memory>
#include <string>
#include <vector>

#include "cards/card.h"

namespace ui {

class CardChoice {
private:
    std::vector<std::unique_ptr<Card>> m_cards;

public:
    void open(const std::vector<std::string>& card_ids);
    void close();

    bool is_open() const {
        return !m_cards.empty();
    }

    std::string run();
};

} // namespace ui
