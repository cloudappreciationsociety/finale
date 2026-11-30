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

static void draw_cards(CombatContext* ctx, Card* card) {
    ctx->deck->draw_cards(card->m_data.properties.at("draw"));
}

// clang-format off
std::unordered_map<std::string, CardEffectFunction> Card::effect_functions = {
    {"fireball", [](CombatContext* ctx, Card* card, Enemy* e) {
        Audio::get().play_sound("fireball");
        deal_damage(ctx, e, card);
    }},
    {"mini_fireball", [](CombatContext* ctx, Card* card, Enemy* e) {
        Audio::get().play_sound("fireball");
        deal_damage(ctx, e, card);
        draw_cards(ctx, card);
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
        ctx->player->add_status_effect(new Strength(card->m_data.properties.at("strength")));
    }},
    {"demon_mask", [](CombatContext* ctx, Card* card, Enemy*) {
        ctx->player->add_status_effect(new DemonMask(card->m_data.properties.at("strength")));
    }},
    {"wall_of_fire", [](CombatContext* ctx, Card* card, Enemy*) {
        ctx->player->add_status_effect(new WallOfFire(card->m_data.properties.at("damage")));
    }},
    {"pocket_icecubes", [](CombatContext* ctx, Card* card, Enemy* e) {
        deal_damage(ctx, e, card);
        e->add_status_effect(new Weak(card->m_data.properties.at("weak")));
    }},
    {"pocket_sand", [](CombatContext* ctx, Card* card, Enemy* e) {
        draw_cards(ctx, card);
        e->add_status_effect(new Vulnerable(card->m_data.properties.at("vulnerable")));
    }},
    {"protein_bar", [](CombatContext* ctx, Card* card, Enemy*) {
        auto current_strength = dynamic_cast<Strength*>(ctx->player->get_status_effect("strength"));
        if (!current_strength) {
            return;
        }
        current_strength->m_amount *= 2;
    }}
};