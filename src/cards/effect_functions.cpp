#include "cards/card.h"

static void damage(Enemy* target, float amount) {
    target->take_damage(amount);
}

// clang-format off
std::unordered_map<std::string, CardEffectFunction> Card::effect_functions = {
    {"fireball", [](Enemy* e) {
        damage(e, 6);
    }}
};