#pragma once

#include <cstddef>
#include <memory>
#include <vector>

#include "raylib.h"

namespace ui {

enum class LayerId { Hud, Screen, Popup, Overlay };

struct Input {
    Vector2 mouse_position = {0.0f, 0.0f};

    // True if something above this element covers the mouse, or a modal layer is open above it
    bool is_blocked = false;
};

class Element {
private:
    bool m_is_marked_for_deletion = false;

public:
    bool m_is_visible = true;

public:
    virtual ~Element() = default;

    // Returns true if the mouse is over this element
    virtual bool update(float /*delta_time*/, const Input& /*input*/) {
        return false;
    }

    virtual void render() const = 0;

    virtual Vector2 get_size() const {
        return {0.0f, 0.0f};
    }

    virtual void set_center(Vector2 /*center*/) {}

    void mark_for_deletion() {
        m_is_marked_for_deletion = true;
    }

    bool is_marked_for_deletion() const {
        return m_is_marked_for_deletion;
    }
};

class Layer {
public:
    // Modal layers consume input from all lower layers if anything within them is visible
    bool m_is_modal;

private:
    std::vector<std::unique_ptr<Element>> m_elements; // Later is on top
    bool m_is_updating = false;

public:
    explicit Layer(bool is_modal = false) : m_is_modal(is_modal) {}

    template<typename T>
    T* add(T* element) {
        m_elements.push_back(std::unique_ptr<Element>(element));
        return element;
    }

    void clear();

    bool blocks_input() const;

    void update(float delta_time, Input& input);
    void render() const;
};

// Only store interactive and modal elements here!!!
class Manager {
public:
    static Manager& get() {
        static Manager instance;
        return instance;
    }

    Layer& layer(LayerId id) {
        return m_layers[static_cast<size_t>(id)];
    }

    template<typename T>
    T* add(LayerId id, T* element) {
        return this->layer(id).add(element);
    }

    void update(float delta_time);
    void render() const;
    void clear();

    bool is_input_blocked(LayerId id) const {
        return m_is_blocked[static_cast<size_t>(id)];
    }

private:
    static constexpr size_t LAYER_COUNT = 4;

    std::vector<Layer> m_layers;
    bool m_is_blocked[LAYER_COUNT] = {false, false, false, false};

private:
    Manager();
};

} // namespace ui