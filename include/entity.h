#pragma once

#include <cstdint>
#include <map>
#include <memory>

#include "raylib.h"
#include "texture.h"

class Entity {
public:
    using Id = uint32_t;

    static std::map<Entity::Id, std::unique_ptr<Entity>>& registry();

    template<typename T>
    static T* insert(T* object) {
        auto ptr = std::unique_ptr<T>(object);
        T* out_ptr = ptr.get();
        Entity::registry().emplace(ptr->id, std::move(ptr));
        return out_ptr;
    }

private:
    static Entity::Id id_counter;

protected:
    bool m_should_delete = false;

public:
    Entity::Id m_id;

public:
    Entity();

    Entity(const Entity&) = delete;
    Entity& operator=(const Entity&) = delete;

    virtual void update(float deltaTime);
    virtual void render() const;

    const bool is_marked_for_deletion() const {
        return m_should_delete;
    }

    void mark_for_deletion() {
        m_should_delete = true;
    }
};