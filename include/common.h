#pragma once

#include <cstdint>

enum class SceneId {
    NoScene = -1,
    None,
    MainMenu,
    Map,
    Combat,
    Win,
    Lose,
    Rest,
    EliteCombat,
    Merchant,
    Boss,
    Tutorial
};