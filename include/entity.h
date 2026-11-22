#pragma once

#include <cstdint>
#include <map>
#include <memory>

#include "constants.h"
#include "raylib.h"
#include "texture.h"

class Entity {
public:
    enum class Status { Inactive, Active };

    using Id = uint32_t;

    static std::map<Entity::Id, std::unique_ptr<Entity>>& registry();
    static void purge();

    template<typename T>
    static T* insert(T* object) {
        auto ptr = std::unique_ptr<T>(object);
        T* out_ptr = ptr.get();
        Entity::registry().emplace(ptr->m_id, std::move(ptr));
        return out_ptr;
    }

private:
    static Entity::Id id_counter;

protected:
    bool m_should_delete = false;

public:
    Entity::Id m_id;
    Vector2 m_position = constants::SCREEN_CENTER;
    Vector2 m_size = {200.0f, 200.0f};
    float m_angle = 0.0f;
    mutable TextureInstance m_texture;
    Entity::Status m_status = Entity::Status::Active;

public:
    Entity();
    Entity(const TextureAsset* texture);
    virtual ~Entity() = default;

    Entity(const Entity&) = delete;
    Entity& operator=(const Entity&) = delete;

    virtual void update(float deltaTime);
    virtual void render() const;

    bool is_marked_for_deletion() const {
        return m_should_delete;
    }

    void mark_for_deletion() {
        m_should_delete = true;
    }

    virtual bool should_update() const {
        return m_status == Entity::Status::Active;
    }

    virtual bool should_render() const {
        return m_status == Entity::Status::Active;
    }

    virtual bool should_animate() const {
        return m_status == Entity::Status::Active && m_texture.m_can_animate;
    }
};