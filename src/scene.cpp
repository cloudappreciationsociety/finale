#include "scene.h"

Scene::~Scene() {
    this->shutdown();
}

void Scene::initialize() {
    m_next_scene_id = SceneId::NoScene;
}

void Scene::render() const {
    if (m_background) {
        m_background->render();
    }
}

void Scene::shutdown() {
    if (m_background) {
        delete m_background;
        m_background = nullptr;
    }

    for (auto e : m_entities) {
        e->mark_for_deletion();
    }
}