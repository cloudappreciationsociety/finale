#pragma once

#include <nlohmann/json.hpp>

#include <cstdint>
#include <string>
#include <vector>

class Actor;
class SequenceEffect;

class StatusEffect {
public:
    enum class Kind { Duration, Intensity };

public:
    std::string m_id;
    std::string m_display_name;
    std::string m_texture;
    Kind m_kind;
    int32_t m_amount;
    Actor* m_owner = nullptr; // Set by Actor::add_status_effect

public:
    static StatusEffect* create(
        const std::string& id,
        int32_t amount,
        const nlohmann::json& params = nlohmann::json::object()
    );

    // {"effect": id, "amount": n, ...extra params}
    static StatusEffect* from_json(const nlohmann::json& spec);

    static bool exists(const std::string& id);
    static std::vector<std::string> all_ids();

    StatusEffect(
        const std::string& id,
        const std::string& display_name,
        const std::string& texture,
        Kind kind,
        int32_t amount
    ) :
        m_id(id),
        m_display_name(display_name),
        m_texture(texture),
        m_kind(kind),
        m_amount(amount) {}

    virtual ~StatusEffect() {}

    // Tooltip text; may depend on the current amount or the owner
    virtual std::string get_description() const = 0;

    // The number drawn on the icon
    virtual int32_t get_display_number() const {
        return m_amount;
    }

    virtual void stack(const StatusEffect& other) {
        m_amount += other.m_amount;
    }

    // Called at the end of the owner's turn
    void tick();
    bool is_expired() const;

    virtual void on_start_of_turn(SequenceEffect&) {}

    virtual void on_end_of_turn(SequenceEffect&) {}

    virtual void on_expired(SequenceEffect&) {}
};
