#include "cards/card.h"

#include <fstream>
#include <iostream>
#include <random>
#include <unordered_set>

#include "effects/effect_player.h"

using json = nlohmann::json;

std::unordered_map<std::string, CardDefinition> Card::definitions;

static CardDefinition build_card_def(const std::string& id, const json& data) {
    CardDefinition cd;

    cd.id = id;
    cd.display_name = data.at("display_name");
    cd.art = data.at("art");
    cd.cost = data.at("cost");
    cd.description = data.value("description", "");

    static const std::unordered_map<std::string, CardType> TYPES =
        {{"attack", CardType::Attack}, {"skill", CardType::Skill}, {"power", CardType::Power}};
    cd.type = TYPES.at(data.at("type"));

    static const std::unordered_map<std::string, CardElement> ELEMENTS =
        {{"neutral", CardElement::Neutral}, {"fire", CardElement::Fire}, {"ice", CardElement::Ice}};
    cd.element = ELEMENTS.at(data.value("element", "neutral"));

    static const std::unordered_map<std::string, CardTargetType> TARGET_TYPES = {
        {"none", CardTargetType::None},
        {"single", CardTargetType::Single}
    };
    cd.target_type = TARGET_TYPES.at(data.value("target_type", "none"));

    cd.properties = data.value("properties", json::object());

    return cd;
}

std::vector<std::string> Card::pick_random_card_ids(size_t count) {
    std::unordered_set<std::string> STARTER_CARDS = {"fireball", "ice_shield"};

    std::vector<std::string> ids;
    for (const auto& entry : Card::definitions) {
        if (STARTER_CARDS.count(entry.first) > 0) {
            continue;
        }

        ids.push_back(entry.first);
    }

    static std::mt19937 gen((std::random_device {}()));
    std::shuffle(ids.begin(), ids.end(), gen);

    if (ids.size() > count) {
        ids.resize(count);
    }

    return ids;
}

bool Card::load_card_defs(const std::string& path) {
    std::ifstream file(path);

    if (!file.is_open()) {
        std::cerr << "Unable to open card data file.\n";
        return false;
    }

    try {
        json data = json::parse(file);
        bool all_loaded = true;

        for (auto it = data.begin(); it != data.end(); ++it) {
            const std::string card_id = it.key();

            try {
                Card::definitions.emplace(card_id, build_card_def(card_id, it.value()));
            } catch (const std::exception& e) {
                std::cerr << "Failed to load card '" << card_id << "': " << e.what() << '\n';
                all_loaded = false;
            }
        }

        return all_loaded;
    } catch (const json::parse_error& e) {
        std::cerr << "JSON syntax error: " << e.what() << '\n';
        return false;
    } catch (const json::exception& e) {
        std::cerr << "JSON error: " << e.what() << '\n';
        return false;
    }
}

Card::Card(const std::string& id) : m_data(Card::definitions.at(id)), m_model(&m_data) {
    m_target_position = m_model.m_position;
    m_target_angle = m_model.m_angle;
    m_target_scale = m_model.get_scale();
}

std::string Card::get_description(const Actor* target) const {
    const std::string& text = m_data.description;

    auto resolve = [&](const std::string& key) -> std::string {
        auto it = m_data.properties.find(key);

        // Not found in properties
        if (it == m_data.properties.end()) {
            return "${" + key + "}";
        }

        float value = it->get<float>();

        if (m_combat_context && m_combat_context->player) {
            if (key == "damage") {
                value = m_combat_context->player->calculate_damage_dealt(value);
                if (target) {
                    value = target->calculate_damage_taken(value);
                }
            } else if (key == "defense") {
                value = m_combat_context->player->calculate_defense_gained(value);
            }
        }

        return std::to_string(static_cast<int32_t>(value));
    };

    std::string formatted_desc;
    size_t i = 0;
    while (i < text.size()) {
        if (text.compare(i, 2, "${") == 0) {
            const size_t end = text.find('}', i + 2);
            if (end != std::string::npos) {
                formatted_desc += resolve(text.substr(i + 2, end - (i + 2)));
                i = end + 1;
                continue;
            }
        }
        formatted_desc += text[i++];
    }

    return formatted_desc;
}

// Powers aren't discarded
bool Card::should_discard_on_play() const {
    return m_data.type != CardType::Power;
}

bool Card::can_play() const {
    return m_combat_context->player->m_mana >= static_cast<uint32_t>(m_data.cost);
}

void Card::play(Enemy* target) {
    m_combat_context->player->spend_mana(m_data.cost);

    auto fn = Card::effect_functions.at(m_data.id);

    SequenceEffect* sequence = new SequenceEffect;
    sequence->m_blocks = true;

    fn(sequence, m_combat_context, this, target);

    if (sequence->effect_count() > 0) {
        EffectPlayer::get().enqueue(sequence);
    } else {
        delete sequence;
    }
}

void Card::set_pose(Vector2 position, float angle, float scale, bool snap) {
    m_target_position = position;
    m_target_angle = angle;
    m_target_scale = scale;

    if (snap) {
        m_model.m_position = position;
        m_model.m_angle = angle;
        m_model.set_scale(scale * (m_is_hovered ? HOVER_SCALE : 1.0f));
    }
}

void Card::update(float delta_time) {
    // Exponential smoothing
    const float t = 1.0f - std::exp(-EASE_SPEED * delta_time);

    const float scale_target = m_target_scale * (m_is_hovered ? HOVER_SCALE : 1.0f);

    m_model.m_position.x += (m_target_position.x - m_model.m_position.x) * t;
    m_model.m_position.y += (m_target_position.y - m_model.m_position.y) * t;
    m_model.m_angle += (m_target_angle - m_model.m_angle) * t;

    const float scale = m_model.get_scale();
    m_model.set_scale(scale + (scale_target - scale) * t);

    m_model.m_description_formatted = this->get_description();
}

void Card::render() const {
    m_model.render();
}