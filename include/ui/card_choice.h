#pragma once

#include "cards/card.h"
#include "ui/base_elements.h"
#include "ui/ui_manager.h"

namespace ui {

class CardChoice: public Element {
private:
    std::vector<std::string> m_card_ids;
    std::function<void(const std::string&)> m_on_card_chosen;
    std::vector<std::unique_ptr<Card>> m_cards;
    TextLabel m_title;
    Button m_skip;

public:
    CardChoice(
        const std::vector<std::string>& card_ids,
        const std::function<void(const std::string&)>& on_card_chosen
    );

    bool update(float delta_time, const Input& input) override;

    void render() const override;
};

} // namespace ui