#include "audio.h"
#include "cards/card.h"
#include "scenes/combat_scene.h"
#include "status_effect.h"

// Helpers
static void deal_damage(CombatContext* ctx, Enemy* target, Card* card) {
    target->take_damage(ctx->player->calculate_damage_dealt(card->m_data.properties.at("damage")));
}

static void deal_damage_to_all(CombatContext* ctx, Card* card) {
    for (auto enemy : *ctx->enemies) {
        deal_damage(ctx, enemy, card);
    }
}

static void gain_defense(CombatContext* ctx, Card* card) {
    ctx->player->gain_defense(card->m_data.properties.at("defense"));
}

// clang-format off
std::unordered_map<std::string, CardEffectFunction> Card::effect_functions = {
    {"fireball", [](CombatContext* ctx, Card* card, Enemy* e) {
        Audio::get().play_sound("fireball");
        deal_damage(ctx, e, card);
    }},
    {"ice_shield", [](CombatContext* ctx, Card* card, Enemy*) {
        gain_defense(ctx, card);
    }},
    {"pyroblast", [](CombatContext* ctx, Card* card, Enemy* e) {
        Audio::get().play_sound("fireball");
        deal_damage(ctx, e, card);
    }},
    {"combustion", [](CombatContext* ctx, Card* card, Enemy*) {
        Audio::get().play_sound("explosion");
        deal_damage_to_all(ctx, card);
    }},
    {"inflame", [](CombatContext* ctx, Card* card, Enemy*) {
        ctx->player->add_status_effect(new Strength(2));
    }}
};