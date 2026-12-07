#include "map.h"

#include <algorithm>

#include "constants.h"
#include "ui/ui.h"

static float random_float(std::mt19937& rng, float low, float high) {
    std::uniform_real_distribution<float> distribution(low, high);
    return distribution(rng);
}

static bool is_invalid(const std::vector<LevelType>& types) {
    static constexpr size_t MIN_ELITE_INDEX = 3;

    for (size_t i = 0; i < types.size() - 1; ++i) {
        // A rest right after a rest, or a merchant right after a merchant
        const bool is_break = types[i] == LevelType::Rest || types[i] == LevelType::Merchant;
        if (is_break && types[i] == types[i + 1]) {
            return true;
        }

        // Elite combat too early
        if (i < MIN_ELITE_INDEX && types[i] == LevelType::EliteCombat) {
            return true;
        }
    }
    return false;
}

static std::vector<LevelType> generate_types(std::mt19937& rng) {
    std::vector<LevelType> middle = {
        LevelType::Combat,
        LevelType::Combat,
        LevelType::EliteCombat,
        LevelType::EliteCombat,
        LevelType::EliteCombat,
        LevelType::Merchant,
        LevelType::Rest,
    };

    std::vector<LevelType> types;
    do {
        std::shuffle(middle.begin(), middle.end(), rng);

        types.clear();
        types.push_back(LevelType::Combat);
        types.insert(types.end(), middle.begin(), middle.end());
        types.push_back(LevelType::Rest);
        types.push_back(LevelType::Boss);
    } while (is_invalid(types));

    return types;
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
    // Where levels can be on screen as fractions of the screen size
    static constexpr float X_MIN = 0.08f;
    static constexpr float X_MAX = 0.92f;
    static constexpr float Y_MIN = 0.25f;
    static constexpr float Y_MAX = 0.75f;

    static constexpr float SLOT_X_MULTIPLIER_MIN = 0.35f;
    static constexpr float SLOT_X_MULTIPLIER_MAX = 0.65f;

    // The most y can change from one level to the next
    static constexpr float MAX_Y_STEP = 0.2f;

    this->reset();

    const std::vector<LevelType> types = generate_types(m_random_gen);
    const size_t level_count = types.size();

    const float slot_width = (X_MAX - X_MIN) / static_cast<float>(level_count);

    float previous_y = 0.0f;

    for (uint32_t i = 0; i < level_count; ++i) {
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

        level->type = types[i];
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