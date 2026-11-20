#include "map.h"

Map::Map() {
    m_levels.push_back(new Level);
}

Map::~Map() {
    m_path.clear();

    for (auto level : m_levels) {
        delete level;
    }
    m_levels.clear();
}