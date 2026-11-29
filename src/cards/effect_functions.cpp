#include "audio.h"
#include "cards/card.h"
#include "scenes/combat_scene.h"

// Helpers
static void deal_damage(Enemy* target, Card* card) {
    target->take_damage(card->m_data.properties.at("damage"));
}

static void deal_damage_to_all(CombatContext* ctx, Card* card) {
    for (auto enemy : *ctx->enemies) {
        deal_damage(enemy, card);
    }
}

static void gain_defense(CombatContext* ctx, Card* card) {
    ctx->player->gain_defense(card->m_data.properties.at("defense"));
}

// clang-format off
std::unordered_map<std::string, CardEffectFunction> Card::effect_functions = {
    {"fireball", [](CombatContext*, Card* card, Enemy* e) {
        Audio::get().play_sound("fireball");
        deal_damage(e, card);
    }},
    {"ice_shield", [](CombatContext* ctx, Card* card, Enemy*) {
        gain_defense(ctx, card);
    }},
    {"pyroblast", [](CombatContext*, Card* card, Enemy* e) {
        Audio::get().play_sound("fireball");
        deal_damage(e, card);
    }},
    {"combustion", [](CombatContext* ctx, Card* card, Enemy*) {
        Audio::get().play_sound("explosion");
        deal_damage_to_all(ctx, card);
    }}
};