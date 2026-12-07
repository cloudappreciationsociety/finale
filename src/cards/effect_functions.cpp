#include "audio.h"
#include "cards/card.h"
#include "effects/effect_player.h"
#include "scenes/combat_scene.h"
#include "status_effect.h"

// Pause between repeated casts of the same card
static constexpr float RECAST_DELAY = 0.3f;

// Helpers
static void deal_damage(CombatContext* ctx, Card* card, Enemy* target) {
    target->take_damage(ctx->player->calculate_damage_dealt(card->m_data.properties.at("damage")));
}

static void deal_damage_to_all(CombatContext* ctx, Card* card) {
    for (auto enemy : *ctx->enemies) {
        deal_damage(ctx, card, enemy);
    }
}

static void gain_defense(CombatContext* ctx, Card* card) {
    ctx->player->gain_defense(card->m_data.properties.at("defense"));
}

static void draw_cards(CombatContext* ctx, Card* card) {
    ctx->deck->draw_cards(card->m_data.properties.at("draw"));
}

static void apply_status_effect(
    const std::string& effect_name,
    const std::string& amount_prop_name,
    Card* card,
    Actor* target
) {
    target->add_status_effect(
        StatusEffect::create(effect_name, card->m_data.properties.value(amount_prop_name, 1))
    );
}

// clang-format off
std::unordered_map<std::string, CardEffectFunction> Card::effect_functions = {
    {"fireball", [](SequenceEffect* seq, CombatContext* ctx, Card* card, Enemy* e) {
        seq->add(new CallbackEffect([ctx, card, e]() {
            Audio::get().play_sound("fireball");
            deal_damage(ctx, card, e);
        }));
    }},
    {"mini_fireball", [](SequenceEffect* seq, CombatContext* ctx, Card* card, Enemy* e) {
        seq->add(new CallbackEffect([ctx, card, e]() {
            Audio::get().play_sound("fireball");
            deal_damage(ctx, card, e);
            draw_cards(ctx, card);
        }));
    }},
    {"ice_shield", [](SequenceEffect* seq, CombatContext* ctx, Card* card, Enemy*) {
        seq->add(new CallbackEffect([ctx, card]() {
            gain_defense(ctx, card);
        }));
    }},
    {"pyroblast", [](SequenceEffect* seq, CombatContext* ctx, Card* card, Enemy* e) {
        seq->add(new CallbackEffect([ctx, card, e]() {
            Audio::get().play_sound("fireball");
            deal_damage(ctx, card, e);
        }));
    }},
    {"combustion", [](SequenceEffect* seq, CombatContext* ctx, Card* card, Enemy*) {
        seq->add(new CallbackEffect([ctx, card]() {
            Audio::get().play_sound("explosion");
            deal_damage_to_all(ctx, card);
        }));
    }},
    {"inflame", [](SequenceEffect* seq, CombatContext* ctx, Card* card, Enemy*) {
        seq->add(new CallbackEffect([ctx, card]() {
            apply_status_effect("strength", "strength", card, ctx->player);
        }));
    }},
    {"demon_mask", [](SequenceEffect* seq, CombatContext* ctx, Card* card, Enemy*) {
        seq->add(new CallbackEffect([ctx, card]() {
            apply_status_effect("demon_mask", "strength", card, ctx->player);
        }));
    }},
    {"wall_of_fire", [](SequenceEffect* seq, CombatContext* ctx, Card* card, Enemy*) {
        seq->add(new CallbackEffect([ctx, card]() {
            apply_status_effect("wall_of_fire", "damage", card, ctx->player);
        }));
    }},
    {"pocket_icecubes", [](SequenceEffect* seq, CombatContext* ctx, Card* card, Enemy* e) {
        seq->add(new CallbackEffect([ctx, card, e]() {
            deal_damage(ctx, card, e);
            if (e->is_alive()) {
                apply_status_effect("weak", "weak", card, e);
            }
        }));
    }},
    {"pocket_sand", [](SequenceEffect* seq, CombatContext* ctx, Card* card, Enemy* e) {
        seq->add(new CallbackEffect([ctx, card, e]() {
            draw_cards(ctx, card);
            apply_status_effect("vulnerable", "vulnerable", card, e);
        }));
    }},
    {"protein_bar", [](SequenceEffect* seq, CombatContext* ctx, Card*, Enemy*) {
        seq->add(new CallbackEffect([ctx]() {
            if (StatusEffect* strength = ctx->player->get_status_effect("strength")) {
                Audio::get().play_sound("munch");
                strength->m_amount *= 2;
            } else {
                Audio::get().play_sound("bruh");
            }
        }));
    }},
    {"mana_well", [](SequenceEffect* seq, CombatContext* ctx, Card* card, Enemy*) {
        seq->add(new CallbackEffect([ctx, card]() {
            apply_status_effect("mana_well", "increase", card, ctx->player);
        }));
    }},
    {"icicle", [](SequenceEffect* seq, CombatContext* ctx, Card* card, Enemy* e) {
        // Decided when played, not when the second cast lands
        const int32_t casts = e->has_status_effect("weak") ? 2 : 1;

        for (int32_t i = 0; i < casts; ++i) {
            if (i > 0) {
                seq->add(new WaitEffect(RECAST_DELAY));
            }

            seq->add(new CallbackEffect([ctx, card, e]() {
                if (e->is_alive()) {
                    deal_damage(ctx, card, e);
                }
                gain_defense(ctx, card);
            }));
        }
    }},
    {"frost_wave", [](SequenceEffect* seq, CombatContext* ctx, Card* card, Enemy*) {
        seq->add(new CallbackEffect([]() {
            Audio::get().play_sound("frost_wave");
        }))->add(new WaitEffect(0.75f))->add(new CallbackEffect([ctx, card]() {
            for (auto enemy : *ctx->enemies) {
                apply_status_effect("vulnerable", "vulnerable", card, enemy);
            }
        }))->add(new WaitEffect(0.25f))->add(new CallbackEffect([ctx, card]() {
            for (auto enemy : *ctx->enemies) {
                apply_status_effect("weak", "weak", card, enemy);
            }
        }));
    }},
    {"twin_fireball", [](SequenceEffect* seq, CombatContext* ctx, Card* card, Enemy* e) {
        for (int32_t i = 0; i < 2; ++i) {
            if (i > 0) {
                seq->add(new WaitEffect(RECAST_DELAY));
            }

            seq->add(new CallbackEffect([ctx, card, e]() {
                if (e->is_alive()) {
                    Audio::get().play_sound("fireball");
                    deal_damage(ctx, card, e);
                }
            }));
        }
    }},
    {"fight", [](SequenceEffect* seq, CombatContext* ctx, Card* card, Enemy* e) {
        seq->add(new CallbackEffect([ctx, card, e]() {
            if (e->get_intent().value.empty()) {
                Audio::get().play_sound("bruh");
                return;
            }

            Audio::get().play_sound("watch_it");
            apply_status_effect("strength", "strength", card, ctx->player);
        }));
    }},
    {"ice_tome", [](SequenceEffect* seq, CombatContext* ctx, Card* card, Enemy*) {
        seq->add(new CallbackEffect([ctx, card]() {
            gain_defense(ctx, card);
            draw_cards(ctx, card);
        }));
    }},
    {"frost_armor", [](SequenceEffect* seq, CombatContext* ctx, Card* card, Enemy*) {
        seq->add(new CallbackEffect([ctx, card]() {
            apply_status_effect("frost_armor", "defense", card, ctx->player);
        }));
    }},
    {"crystallize", [](SequenceEffect* seq, CombatContext* ctx, Card* card, Enemy*) {
        seq->add(new CallbackEffect([ctx, card]() {
            apply_status_effect("crystallize", "", card, ctx->player);
        }));
    }},
    {"snowball", [](SequenceEffect* seq, CombatContext* ctx, Card* card, Enemy* e) {
        seq->add(new CallbackEffect([ctx, card, e]() {
            float damage = ctx->player->m_defense;
            card->m_data.properties["damage"] = damage;

            if (damage == 0.0f) {
                Audio::get().play_sound("bruh");
            } else {
                deal_damage(ctx, card, e);
            }
        }));
    }},
    {"clone_shield", [](SequenceEffect* seq, CombatContext* ctx, Card*, Enemy*) {
        seq->add(new CallbackEffect([ctx]() {
            ctx->player->m_defense *= 2.0f;
        }));
    }},
    {"backpack", [](SequenceEffect* seq, CombatContext* ctx, Card*, Enemy*) {
        seq->add(new CallbackEffect([ctx]() {
            ctx->player->gain_defense(static_cast<float>(ctx->deck->m_discard_pile.size()));
        }));
    }}
};