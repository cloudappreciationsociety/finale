#include "ui/ui_manager.h"

#include <algorithm>

namespace ui {

// ============================================================================
// Layer
// ============================================================================

void Layer::clear() {
    if (m_is_updating) {
        for (auto& element : m_elements) {
            element->mark_for_deletion();
        }
    } else {
        m_elements.clear();
    }
}

bool Layer::blocks_input() const {
    if (!m_is_modal) {
        return false;
    }

    for (const auto& element : m_elements) {
        if (!element->is_marked_for_deletion() && element->m_is_visible) {
            return true;
        }
    }

    return false;
}

void Layer::update(float delta_time, Input& input) {
    m_is_updating = true;

    // The top-most element first, so it gets the mouse before the ones it covers
    for (size_t i = m_elements.size(); i > 0; --i) {
        Element& element = *m_elements[i - 1];

        if (element.is_marked_for_deletion() || !element.m_is_visible) {
            continue;
        }

        if (element.update(delta_time, input)) {
            input.is_blocked = true;
        }
    }

    m_elements.erase(
        std::remove_if(
            m_elements.begin(),
            m_elements.end(),
            [](const std::unique_ptr<Element>& element) {
                return element->is_marked_for_deletion();
            }
        ),
        m_elements.end()
    );

    m_is_updating = false;
}

void Layer::render() const {
    for (const auto& element : m_elements) {
        if (!element->is_marked_for_deletion() && element->m_is_visible) {
            element->render();
        }
    }
}

// ============================================================================
// Manager
// ============================================================================

Manager::Manager() {
    m_layers.reserve(LAYER_COUNT);

    m_layers.push_back(Layer(false)); // Hud
    m_layers.push_back(Layer(true)); // Screen
    m_layers.push_back(Layer(true)); // Popup
    m_layers.push_back(Layer(false)); // Overlay
}

void Manager::update(float delta_time) {
    Input input;
    input.mouse_position = GetMousePosition();
    input.is_blocked = false;

    for (size_t i = LAYER_COUNT; i > 0; --i) {
        const size_t index = i - 1;

        // What this layer sees is whatever the layers above it left uncovered
        m_is_blocked[index] = input.is_blocked;

        m_layers[index].update(delta_time, input);

        if (m_layers[index].blocks_input()) {
            input.is_blocked = true;
        }
    }
}

void Manager::render() const {
    for (const Layer& layer : m_layers) {
        layer.render();
    }
}

void Manager::clear() {
    for (Layer& layer : m_layers) {
        layer.clear();
    }
}

} // namespace ui