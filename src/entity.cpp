#include "entity.h"

uint32_t Entity::id_counter = 0;

std::map<Entity::Id, std::unique_ptr<Entity>>& Entity::registry() {
    static std::map<Entity::Id, std::unique_ptr<Entity>> registry;
    return registry;
}

Entity::Entity() : m_id {Entity::id_counter++} {}

void Entity::update(float deltaTime) {}

void Entity::render() const {}