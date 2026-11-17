#pragma once

#include "constants.h"
#include "entity.h"

enum class SceneId { NoScene = -1 };

class Scene {
protected:
    Vector2 m_origin = constants::SCREEN_CENTER;
    Entity* m_background = nullptr;

    std::vector<Entity*> m_entities;
    SceneId m_next_scene_id = SceneId::NoScene;

public:
    Scene() = default;
    virtual ~Scene();

    Scene(const Scene&) = delete;
    Scene& operator=(const Scene&) = delete;

    virtual void initialize();
    virtual void update(float delta_time) = 0;
    virtual void render() const = 0;
    virtual void render_ui() const = 0;

    virtual void shutdown();
};