#include "map.h"

#include <algorithm>

#include "constants.h"
#include "ui/ui.h"

static float random_float(std::mt19937& rng, float low, float high) {
    std::uniform_real_distribution<float> distribution(low, high);
    return distribution(rng);
}

static LevelType choose_type(
    std::mt19937& rng,
    uint32_t index,
    LevelType previous,
    uint32_t elite_count,
    uint32_t rest_count,
    uint32_t merchant_count
) {
    static const LevelType TYPES[4] =
        {LevelType::Combat, LevelType::EliteCombat, LevelType::Rest, LevelType::Merchant};

    static constexpr double COMBAT_WEIGHT = 50.0;
    static constexpr double ELITE_WEIGHT = 15.0;
    static constexpr double REST_WEIGHT = 20.0;
    static constexpr double MERCHANT_WEIGHT = 15.0;
    double weights[4] = {COMBAT_WEIGHT, ELITE_WEIGHT, REST_WEIGHT, MERCHANT_WEIGHT};

    // Can't have consecutive rests and merchants
    const bool previous_was_no_combat =
        previous == LevelType::Rest || previous == LevelType::Merchant;

    // Too early for an elite
    static constexpr uint32_t MIN_ELITE_INDEX = 2;
    static constexpr uint32_t MAX_ELITES = 2;
    if (index < MIN_ELITE_INDEX || elite_count >= MAX_ELITES) {
        weights[1] = 0.0;
    }

    static constexpr uint32_t MIN_REST_INDEX = 3;
    static constexpr uint32_t MAX_RESTS = 2;
    if (previous_was_no_combat || rest_count >= MAX_RESTS || index == Map::LEVEL_COUNT - 3
        || index < MIN_REST_INDEX) {
        weights[2] = 0.0;
    }

    static constexpr uint32_t MAX_MERCHANTS = 0;
    if (previous_was_no_combat || merchant_count >= MAX_MERCHANTS) {
        weights[3] = 0.0;
    }

    std::discrete_distribution<int> distribution(weights, weights + 4);

    return TYPES[distribution(rng)];
}

Map::Map() : m_random_gen(std::random_device {}()) {}

Map::~Map() {
    this->reset();
}

void Map::reset() {
    for (auto level : m_levels) {
        delete level;
    }
    m_levels.clear();
    m_next_index = 0;
}

void Map::generate() {
    // Where levels can be on screen, as fractions of the screen size
    static constexpr float X_MIN = 0.08f;
    static constexpr float X_MAX = 0.92f;
    static constexpr float Y_MIN = 0.25f;
    static constexpr float Y_MAX = 0.75f;

    static constexpr float SLOT_X_MULTIPLIER_MIN = 0.35f;
    static constexpr float SLOT_X_MULTIPLIER_MAX = 0.65f;

    // The most y can change from one level to the next
    static constexpr float MAX_Y_STEP = 0.2f;

    this->reset();

    const float slot_width = (X_MAX - X_MIN) / static_cast<float>(LEVEL_COUNT);

    LevelType previous_type = LevelType::Combat;
    float previous_y = 0.0f;

    uint32_t elite_count = 0;
    uint32_t rest_count = 0;
    uint32_t merchant_count = 0;

    for (uint32_t i = 0; i < LEVEL_COUNT; ++i) {
        Level* level = new Level;
        level->row = 0;
        level->col = i;

        // x: one slot per level, left to right, so x always increases
        const float x = X_MIN
            + slot_width
                * (static_cast<float>(i)
                   + random_float(m_random_gen, SLOT_X_MULTIPLIER_MIN, SLOT_X_MULTIPLIER_MAX));

        // y: anywhere for the first level, then a bounded random step from the one before
        float y = random_float(m_random_gen, Y_MIN, Y_MAX);
        if (i > 0) {
            y = previous_y + random_float(m_random_gen, -MAX_Y_STEP, MAX_Y_STEP);
            y = std::min(std::max(y, Y_MIN), Y_MAX);
        }

        level->position = {x, y};
        previous_y = y;

        // The first level is a fight, the last is the boss, the second-last is a rest
        if (i == 0) {
            level->type = LevelType::Combat;
        } else if (i == LEVEL_COUNT - 1) {
            level->type = LevelType::Boss;
        } else if (i == LEVEL_COUNT - 2) {
            level->type = LevelType::Rest;
        } else {
            level->type = choose_type(
                m_random_gen,
                i,
                previous_type,
                elite_count,
                rest_count,
                merchant_count
            );

            if (level->type == LevelType::EliteCombat) {
                ++elite_count;
            } else if (level->type == LevelType::Rest) {
                ++rest_count;
            } else if (level->type == LevelType::Merchant) {
                ++merchant_count;
            }
        }

        previous_type = level->type;
        m_levels.push_back(level);
    }

    for (size_t i = 0; i + 1 < m_levels.size(); ++i) {
        m_levels[i]->adj_levels.push_back(m_levels[i + 1]);
    }
}

const Level* Map::get_next_level() const {
    return (m_next_index < m_levels.size()) ? m_levels[m_next_index] : nullptr;
}

void Map::advance() {
    if (m_next_index < m_levels.size()) {
        ++m_next_index;
    }
}
