#include "entity.h"

uint32_t Entity::id_counter = 0;

std::map<Entity::Id, std::unique_ptr<Entity>>& Entity::registry() {
    static std::map<Entity::Id, std::unique_ptr<Entity>> registry;
    return registry;
}

void Entity::purge() {
    // Delete objects marked for deletion
    // Ugly C++11 iterate-and-erase stuff
    for (auto it = Entity::registry().begin(); it != Entity::registry().end();) {
        if (it->second->is_marked_for_deletion()) {
            it = Entity::registry().erase(it);
        } else {
            ++it;
        }
    }
}

Entity::Entity() : m_id {Entity::id_counter++} {}

Entity::Entity(const TextureAsset* texture) : m_id(Entity::id_counter++), m_texture(texture) {}

void Entity::update(float delta_time) {
    if (!this->should_update()) {
        return;
    }

    if (this->should_animate()) {
        m_texture.animate(delta_time);
    }
}

void Entity::render() const {
    if (!this->should_render()) {
        return;
    }

    if (m_texture.is_loaded()) {
        m_texture.m_position = m_position;
        m_texture.m_size = m_size;
        m_texture.m_rotation = m_angle;

        m_texture.render();
    }
}