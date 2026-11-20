#include "combat_scene.h"

#include <algorithm>

#include "asset_manager.h"
#include "card.h"
#include "ui.h"

// All possible combat encounters
static const std::unordered_map<std::string, Room> rooms = []() {
    std::unordered_map<std::string, Room> t;

    t.emplace("single_skeleton", Room {"bg_cave", {{Enemy::Type::Skeleton, 50.0f, {0.75f, 0.5f}}}});
    t.emplace(
        "skeletons",
        Room {
            "bg_cave",
            {{Enemy::Type::Skeleton, 60.0f, {0.6f, 0.45f}},
             {Enemy::Type::Skeleton, 50.0f, {0.85f, 0.5f}},
             {Enemy::Type::Skeleton, 40.0f, {0.725f, 0.6f}}}
        }
    );

    return t;
}();

static constexpr uint32_t MAX_HAND_SIZE = 10;

// Where the pile icons are drawn so cards can fly to and from them.
static Vector2 draw_pile_position() {
    return {constants::SCREEN_SIZE.x * 0.1f, constants::SCREEN_SIZE.y * 0.9f};
}

static Vector2 discard_pile_position() {
    return {constants::SCREEN_SIZE.x * (1.0f - 0.1f), constants::SCREEN_SIZE.y * 0.9f};
}

CombatScene::CombatScene() : m_random_gen(std::random_device {}()) {
    m_id = SceneId::Combat;
}

void CombatScene::shuffle_cards(std::vector<Card*>& cards) {
    std::shuffle(cards.begin(), cards.end(), m_random_gen);
}

void CombatScene::start_player_turn() {
    this->draw_cards();
    m_player->on_start_of_turn();
}

void CombatScene::end_player_turn() {
    m_player->on_end_of_turn();
}

void CombatScene::start_enemy_turn() {
    for (Enemy* enemy : m_enemies) {
        enemy->on_start_of_turn();
    }
}

void CombatScene::end_enemy_turn() {
    for (Enemy* enemy : m_enemies) {
        enemy->on_end_of_turn();
    }
}

void CombatScene::draw_cards() {
    static constexpr uint32_t BASE_DRAW_COUNT = 5;

    uint32_t draw_count = BASE_DRAW_COUNT;
    this->queue_draw(draw_count);
}

void CombatScene::queue_draw(uint32_t count) {
    m_cards_to_draw += count;
}

bool CombatScene::draw_card() {
    if (m_draw_pile.empty()) {
        if (m_discard_pile.empty()) {
            return false;
        }

        // Out of cards: the discard pile becomes the new, shuffled, draw pile
        m_draw_pile = m_discard_pile;
        m_discard_pile.clear();
        this->shuffle_cards(m_draw_pile);
    }

    Card* card = m_draw_pile.back();
    m_draw_pile.pop_back();

    // Discard any cards we cannot fit
    if (m_hand.size() >= MAX_HAND_SIZE) {
        m_discard_pile.push_back(card);
        return true;
    }

    static constexpr float DRAWN_CARD_START_SCALE = 0.12;
    card->m_is_hovered = false;
    card->set_pose(draw_pile_position(), 0.0f, DRAWN_CARD_START_SCALE, true);

    m_hand.push_back(card);
    this->layout_hand();

    return true;
}

void CombatScene::discard_hand() {
    for (Card* card : m_hand) {
        card->m_is_hovered = false;
        m_discard_pile.push_back(card);
    }

    m_hand.clear();
}

void CombatScene::layout_hand() {
    // The cards sit on an arc, each turned to face away from the arc's center below the screen
    constexpr float CARD_HEIGHT = 0.25f;
    constexpr float RADIUS = 0.85f;
    constexpr float ANGLE_STEP = 6.0f; // Degrees between neighbouring cards
    constexpr float MAX_ARC = 40.0f; // The whole fan never spans more than this many degrees
    constexpr float VISIBLE =
        0.55f; // Middle card's center, this many card heights above the bottom edge

    const int32_t count = static_cast<int32_t>(m_hand.size());
    if (count == 0) {
        return;
    }

    const float screen_height = constants::SCREEN_SIZE.y;
    const float card_height = screen_height * CARD_HEIGHT;
    const float scale = card_height / CardModel::BASE_HEIGHT;
    const float radius = screen_height * RADIUS;

    // Initially ANGLE_STEP apart, squeezed together the hand grows to stay within MAX_ARC.
    const float angle_step =
        (count > 1) ? std::min(ANGLE_STEP, MAX_ARC / static_cast<float>(count - 1)) : 0.0f;

    // The middle card's center, and the center of the arc below it
    const float middle_y = constants::SCREEN_SIZE.y - card_height * VISIBLE;
    const Vector2 pivot = {constants::SCREEN_CENTER.x, middle_y + radius};

    for (int32_t i = 0; i < count; ++i) {
        // -2, -1, 0, 1, 2 for five cards: 0 is the middle of the fan
        const float offset = static_cast<float>(i) - static_cast<float>(count - 1) / 2.0f;
        const float degrees = offset * angle_step;
        const float radians = degrees * DEG2RAD;

        const Vector2 position = {
            pivot.x + radius * std::sin(radians),
            pivot.y - radius * std::cos(radians)
        };

        m_hand[i]->set_pose(position, degrees, scale);
        m_hand[i]->get_model().m_z_index = i;
    }
}

void CombatScene::render_hand() const {
    std::vector<Card*> ordered = m_hand;

    std::stable_sort(ordered.begin(), ordered.end(), [](Card* a, Card* b) {
        return a->get_model().m_z_index < b->get_model().m_z_index;
    });

    for (Card* card : ordered) {
        card->render();
    }
}

void CombatScene::load_room(const std::string& room_name) {
    const Room& room = rooms.at(room_name);

    this->load_background(room.bg_texture);

    for (const auto& spawn : room.spawns) {
        Enemy* enemy = Enemy::from_type(spawn.type);
        enemy->m_position = {
            spawn.position.x * constants::SCREEN_SIZE.x,
            spawn.position.y * constants::SCREEN_SIZE.y
        };

        if (spawn.health > 0.0f) {
            enemy->reset_health(spawn.health);
        }

        m_enemies.push_back(enemy);
    }
}

void CombatScene::initialize() {
    m_player->m_position = {constants::SCREEN_SIZE.x * 0.25f, constants::SCREEN_CENTER.y};

    m_hand.clear();
    m_discard_pile.clear();
    m_draw_pile.clear();

    for (const auto& card : *m_deck) {
        m_draw_pile.push_back(card.get());
    }

    this->shuffle_cards(m_draw_pile);

    this->start_player_turn();
}

void CombatScene::update(float delta_time) {
    m_player->update(delta_time);

    static constexpr float DRAW_INTERVAL = 0.12f;
    if (m_cards_to_draw > 0) {
        m_draw_timer -= delta_time;

        if (m_draw_timer <= 0.0f) {
            m_draw_timer = DRAW_INTERVAL;

            if (this->draw_card()) {
                --m_cards_to_draw;
            } else {
                m_cards_to_draw = 0;
            }
        }
    }

    for (const auto& card : *m_deck) {
        card->update(delta_time);
    }

    for (Enemy* enemy : m_enemies) {
        enemy->update(delta_time);
    }

    if (m_is_turn_state_complete) {
        m_is_turn_state_complete = false;

        if (m_turn_state == Turn::Player) {
            this->end_player_turn();
            m_turn_state = Turn::Enemy;
            this->start_enemy_turn();
        } else {
            this->end_enemy_turn();

            // Completed 1 turn cycle, so increment the turn number
            ++m_turn_number;
            m_turn_state = Turn::Player;
            this->start_player_turn();
        }
    }
}

void CombatScene::render() const {
    Scene::render();

    m_player->render();

    for (Enemy* enemy : m_enemies) {
        enemy->render();
    }
}

void CombatScene::render_ui() const {
    // Mana indicator
    ui::Icon mana_icon("i_mana");
    mana_icon.m_texture.m_position = {
        constants::SCREEN_SIZE.x * 0.15f,
        constants::SCREEN_SIZE.y * 0.8f
    };
    mana_icon.m_texture.m_size = {125.0f, 125.0f};
    mana_icon.render();

    ui::text_outlined(
        "main",
        TextFormat("%i/%i", m_player->m_mana, m_player->m_max_mana),
        mana_icon.m_texture.m_position,
        36,
        WHITE,
        1.5f,
        BLACK
    );

    // Draw pile
    ui::Icon draw_pile_icon("i_card_pile");
    draw_pile_icon.m_texture.m_position = draw_pile_position();
    draw_pile_icon.m_texture.m_size = {100.0f, 100.0f};
    draw_pile_icon.m_texture.m_is_flipped_x = true;
    draw_pile_icon.render();

    ui::text_outlined(
        "main",
        TextFormat("%i", m_draw_pile.size()),
        {draw_pile_icon.m_texture.m_position.x + draw_pile_icon.m_texture.m_size.x * 0.35f,
         draw_pile_icon.m_texture.m_position.y + draw_pile_icon.m_texture.m_size.y * 0.35f},
        36,
        WHITE,
        1.5f,
        BLACK
    );

    // Discard pile
    ui::Icon discard_pile_icon("i_card_pile");
    discard_pile_icon.m_texture.m_position = discard_pile_position();
    discard_pile_icon.m_texture.m_size = {100.0f, 100.0f};
    discard_pile_icon.m_texture.m_tint = Fade(WHITE, 0.5f);
    discard_pile_icon.render();

    ui::text_outlined(
        "main",
        TextFormat("%i", m_discard_pile.size()),
        {discard_pile_icon.m_texture.m_position.x - discard_pile_icon.m_texture.m_size.x * 0.35f,
         discard_pile_icon.m_texture.m_position.y + discard_pile_icon.m_texture.m_size.y * 0.35f},
        36,
        WHITE,
        1.5f,
        BLACK
    );

    // Turn button
    ui::Icon turn_button("ui_end_turn_btn");
    turn_button.m_texture.m_position = {
        constants::SCREEN_SIZE.x * 0.85f,
        constants::SCREEN_SIZE.y * 0.8f
    };
    turn_button.m_texture.m_size = {200.0f, 150.0f};
    turn_button.render();

    ui::text_outlined("main", "End turn", turn_button.m_texture.m_position, 24, WHITE, 1.5f, BLACK);

    // Statuses
    m_player->render_ui();

    this->render_hand();

    for (auto enemy : m_enemies) {
        enemy->render_ui();
    }

    return;
}

void CombatScene::shutdown() {
    m_player = nullptr;

    m_hand.clear();
    m_draw_pile.clear();
    m_discard_pile.clear();

    for (auto enemy : m_enemies) {
        delete enemy;
    }
    m_enemies.clear();

    Scene::shutdown();
}