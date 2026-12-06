#pragma once

#include "common.h"
#include "constants.h"
#include "entity.h"

class Scene {
protected:
    Vector2 m_origin = constants::SCREEN_CENTER;
    Entity* m_background = nullptr;

    std::vector<Entity*> m_entities;

public:
    SceneId m_id = SceneId::None;
    SceneId m_next_scene_id = SceneId::NoScene;
    bool m_should_quit = false;

public:
    Scene(SceneId id);
    virtual ~Scene();

    Scene(const Scene&) = delete;
    Scene& operator=(const Scene&) = delete;

    void load_background(const std::string& texture);

    virtual void initialize() = 0;
    virtual void update(float delta_time) = 0;
    virtual void render() const;
    virtual void render_ui() const {};
    virtual void shutdown();
};