#pragma once

#include <string>
#include <vector>

class Player;
struct CombatContext;

class Relic {
public:
    std::string m_id;
    std::string m_display_name;
    std::string m_description;
    std::string m_texture;

public:
    static Relic* create(const std::string& id);

    static std::vector<std::string> all_ids();

    static std::vector<std::string> get_random_relics(
        size_t count,
        const std::vector<std::string>& exclude = std::vector<std::string>()
    );

    Relic(
        const std::string& id,
        const std::string& display_name,
        const std::string& description,
        const std::string& texture
    ) :
        m_id(id),
        m_display_name(display_name),
        m_description(description),
        m_texture(texture) {}

    virtual ~Relic() {}

    virtual void on_pickup(Player&) {}

    virtual void on_combat_start(CombatContext&) {}

    virtual void on_end_of_turn(CombatContext&) {}
};