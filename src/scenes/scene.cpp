#include "scenes/scene.h"

#include "asset_manager.h"

Scene::Scene(SceneId id) : m_id(id) {}

Scene::~Scene() {
    this->shutdown();
}

void Scene::initialize() {
    m_next_scene_id = SceneId::NoScene;
}

void Scene::load_background(const std::string& texture) {
    if (m_background) {
        delete m_background;
        m_background = nullptr;
    }

    m_background = new Entity(AssetManager::get().get_texture(texture));
    m_background->m_position = constants::SCREEN_CENTER;
    m_background->m_size = constants::SCREEN_SIZE;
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

    m_next_scene_id = SceneId::NoScene;
}