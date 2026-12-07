#include "relic.h"

#include "player.h"
#include "scenes/combat_scene.h"
#include "status_effect.h"

class Barbell: public Relic {
public:
    Barbell() :
        Relic("barbell", "Barbell", "At the start of each combat, gain 1 strength", "r_barbell") {}

    void on_combat_start(CombatContext& context) override {
        context.player->add_status_effect(StatusEffect::create("strength", 1));
    }
};

class HealthyApple: public Relic {
public:
    HealthyApple() :
        Relic("healthy_apple", "Healthy Apple", "On pickup, gain 12 max HP", "r_healthy_apple") {}

    void on_pickup(Player& player) override {
        player.m_max_health += 12.0f;
        player.m_health += 12.0f;
    }
};

class Ruby: public Relic {
public:
    Ruby() :
        Relic(
            "ruby",
            "Ruby",
            "Gain 1 max mana. All enemies start combat with 1 strength.",
            "r_ruby"
        ) {}

    void on_pickup(Player& player) override {
        player.m_max_mana += 1;
    }

    void on_combat_start(CombatContext& context) override {
        for (auto enemy : *context.enemies) {
            enemy->add_status_effect(StatusEffect::create("strength", 1));
        }
    }
};

class Sapphire: public Relic {
public:
    Sapphire() :
        Relic(
            "sapphire",
            "Sapphire",
            "When you end your turn with no defense, gain 6 defense.",
            "r_sapphire"
        ) {}

    void on_end_of_turn(CombatContext& context) override {
        if (context.player->m_defense == 0.0f) {
            context.player->gain_defense(6.0f);
        }
    }
};

class Anchor: public Relic {
public:
    Anchor() :
        Relic("anchor", "Anchor", "At the start of each combat, gain 10 defense.", "r_anchor") {}

    void on_combat_start(CombatContext& context) override {
        context.player->gain_defense(10.0f);
    }
};

class GiantCoin: public Relic {
public:
    GiantCoin() : Relic("giant_coin", "Giant Coin", "On pickup, gain 300 gold.", "r_giant_coin") {}

    void on_pickup(Player& player) override {
        player.m_gold += 300;
    }
};

class Lantern: public Relic {
public:
    Lantern() : Relic("lantern", "Lantern", "Gain 2 extra mana on your first turn.", "r_lantern") {}

    void on_combat_start(CombatContext& context) override {
        context.player->m_mana += 2;
    }
};

class CoolRock: public Relic {
public:
    CoolRock() :
        Relic(
            "cool_rock",
            "Cool Rock",
            "At the start of each combat, gain 1 dexterity",
            "r_cool_rock"
        ) {}

    void on_combat_start(CombatContext& context) override {
        context.player->add_status_effect(StatusEffect::create("dexterity", 1));
    }
};

struct RelicEntry {
    const char* id;
    Relic* (*constructor)();
};

template<typename T>
static Relic* construct_relic() {
    return new T;
}

// Factory lookup table
static const RelicEntry RELIC_TABLE[] = {
    {"barbell", &construct_relic<Barbell>},
    {"healthy_apple", &construct_relic<HealthyApple>},
    {"ruby", &construct_relic<Ruby>},
    {"sapphire", &construct_relic<Sapphire>},
    {"anchor", &construct_relic<Anchor>},
    {"giant_coin", &construct_relic<GiantCoin>},
    {"lantern", &construct_relic<Lantern>},
    {"cool_rock", &construct_relic<CoolRock>}
};

static constexpr size_t RELIC_COUNT = sizeof(RELIC_TABLE) / sizeof(RELIC_TABLE[0]);

Relic* Relic::create(const std::string& id) {
    for (size_t i = 0; i < RELIC_COUNT; ++i) {
        if (id == RELIC_TABLE[i].id) {
            return RELIC_TABLE[i].constructor();
        }
    }

    return nullptr;
}

std::vector<std::string> Relic::all_ids() {
    std::vector<std::string> ids;
    for (size_t i = 0; i < RELIC_COUNT; ++i) {
        ids.push_back(RELIC_TABLE[i].id);
    }
    return ids;
}

std::vector<std::string>
Relic::get_random_relics(size_t count, const std::vector<std::string>& exclude) {
    static std::mt19937 rng {std::random_device {}()};

    std::vector<std::string> pool;
    for (size_t i = 0; i < RELIC_COUNT; ++i) {
        const std::string id = RELIC_TABLE[i].id;
        if (std::find(exclude.begin(), exclude.end(), id) == exclude.end()) {
            pool.push_back(id);
        }
    }

    std::shuffle(pool.begin(), pool.end(), rng);
    if (pool.size() > count) {
        pool.resize(count);
    }
    return pool;
}
