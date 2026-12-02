#pragma once

class GameObject;
class Transform;
class Scene;

class Component {
public:
    // ==============================
    // Constructor y destructor
    // ==============================
    Component() = default;
    Component(const Component&) = delete;
    Component& operator=(const Component&) = delete;
    virtual ~Component() = default;

    // ==============================
    // Acceso al objeto y estado
    // ==============================
    GameObject& object() const;
    Transform& transform() const;

    bool isEnabled() const { return enabled_; }
    void setEnabled(bool value) { enabled_ = value; }

protected:
    // ==============================
    // Ciclo de vida
    // ==============================
    virtual void onStart() {}
    virtual void onUpdate(float deltaTime) { (void)deltaTime; }

private:
    // ==============================
    // Estado interno
    // ==============================
    friend class GameObject;
    GameObject* owner_ = nullptr;
    friend class Scene;
    bool enabled_ = true;
    bool started_ = false;
};