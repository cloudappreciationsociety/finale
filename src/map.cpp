#include "map.h"

#include <algorithm>

#include "constants.h"
#include "ui/ui.h"

static float random_float(std::mt19937& rng, float low, float high) {
    std::uniform_real_distribution<float> distribution(low, high);
    return distribution(rng);
}

// Map layout rules
static constexpr uint32_t MIN_ELITE_INDEX = 2;
static constexpr uint32_t MAX_ELITES = 2;

static constexpr uint32_t MIN_REST_INDEX = 3;
static constexpr uint32_t REQUIRED_RESTS = 1; // Not counting the one before the boss
static constexpr uint32_t MAX_RESTS = 2;

static constexpr uint32_t MIN_MERCHANT_INDEX = 1;
static constexpr uint32_t REQUIRED_MERCHANTS = 2;
static constexpr uint32_t MAX_MERCHANTS = 2;

static uint32_t min_index_of(LevelType type) {
    return (type == LevelType::Rest) ? MIN_REST_INDEX : MIN_MERCHANT_INDEX;
}

// Picks the type of every level:
//   1. Fixed levels: a fight first, a rest before the boss, the boss last.
//   2. The required rests and merchants go into random free slots.
//   3. Every other free slot is rolled.
// A rest is never next to another rest, nor a merchant next to another merchant; a rest next
// to a merchant is fine.
static std::vector<LevelType> generate_types(std::mt19937& rng) {
    const uint32_t count = Map::LEVEL_COUNT;

    std::vector<LevelType> types(count, LevelType::Combat);
    types[count - 1] = LevelType::Boss;
    types[count - 2] = LevelType::Rest;

    // Free slots: everything between the first fight and the pre-boss rest
    const uint32_t first_free = 1;
    const uint32_t last_free = count - 3;

    auto can_place = [&types](uint32_t i, LevelType type) {
        return types[i] == LevelType::Combat && types[i - 1] != type && types[i + 1] != type;
    };

    // 2. Required rests and merchants
    //  Placing them in a random order with random slots can
    //    paint itself into a corner, so start over a few times if it does.
    std::vector<LevelType> required;
    required.insert(required.end(), REQUIRED_RESTS, LevelType::Rest);
    required.insert(required.end(), REQUIRED_MERCHANTS, LevelType::Merchant);

    static constexpr uint32_t MAX_ATTEMPTS = 100;
    bool placed_all = false;

    for (uint32_t attempt = 0; attempt < MAX_ATTEMPTS && !placed_all; ++attempt) {
        for (uint32_t i = first_free; i <= last_free; ++i) {
            types[i] = LevelType::Combat;
        }

        std::shuffle(required.begin(), required.end(), rng);
        placed_all = true;

        for (LevelType type : required) {
            std::vector<uint32_t> candidates;
            for (uint32_t i = std::max(first_free, min_index_of(type)); i <= last_free; ++i) {
                if (can_place(i, type)) {
                    candidates.push_back(i);
                }
            }

            if (candidates.empty()) {
                placed_all = false;
                break;
            }

            std::uniform_int_distribution<size_t> pick(0, candidates.size() - 1);
            types[candidates[pick(rng)]] = type;
        }
    }

    // 3. Roll the rest
    uint32_t elite_count = 0;
    uint32_t rest_count = 0;
    uint32_t merchant_count = 0;
    for (uint32_t i = first_free; i <= last_free; ++i) {
        rest_count += (types[i] == LevelType::Rest) ? 1 : 0;
        merchant_count += (types[i] == LevelType::Merchant) ? 1 : 0;
    }

    static const LevelType TYPES[4] =
        {LevelType::Combat, LevelType::EliteCombat, LevelType::Rest, LevelType::Merchant};

    static constexpr double COMBAT_WEIGHT = 50.0;
    static constexpr double ELITE_WEIGHT = 15.0;
    static constexpr double REST_WEIGHT = 20.0;
    static constexpr double MERCHANT_WEIGHT = 15.0;

    for (uint32_t i = first_free; i <= last_free; ++i) {
        if (types[i] != LevelType::Combat) {
            continue; // Already a required rest or merchant
        }

        double weights[4] = {COMBAT_WEIGHT, ELITE_WEIGHT, REST_WEIGHT, MERCHANT_WEIGHT};

        if (i < MIN_ELITE_INDEX || elite_count >= MAX_ELITES) {
            weights[1] = 0.0;
        }
        if (!can_place(i, LevelType::Rest) || i < MIN_REST_INDEX || rest_count >= MAX_RESTS) {
            weights[2] = 0.0;
        }
        if (!can_place(i, LevelType::Merchant) || i < MIN_MERCHANT_INDEX
            || merchant_count >= MAX_MERCHANTS) {
            weights[3] = 0.0;
        }

        std::discrete_distribution<int> distribution(weights, weights + 4);
        types[i] = TYPES[distribution(rng)];

        elite_count += (types[i] == LevelType::EliteCombat) ? 1 : 0;
        rest_count += (types[i] == LevelType::Rest) ? 1 : 0;
        merchant_count += (types[i] == LevelType::Merchant) ? 1 : 0;
    }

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

    const float slot_width = (X_MAX - X_MIN) / static_cast<float>(LEVEL_COUNT);

    const std::vector<LevelType> types = generate_types(m_random_gen);

    float previous_y = 0.0f;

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