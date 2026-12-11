#pragma once

#include <array>
#include <GLFW/glfw3.h>
#include <glm/vec2.hpp>

class Input {
public:
    explicit Input(GLFWwindow* window);
    Input(const Input&) = delete;
    Input& operator=(const Input&) = delete;
    ~Input();

    void update();
    void finishFrame();

    // Down consulta el estado sostenido; Pressed detecta la transición de este fotograma.
    bool isKeyDown(int key) const;
    bool isKeyPressed(int key) const;
    glm::vec2 leftStick() const { return leftStick_; }
    glm::vec2 rightStick() const { return rightStick_; }
    void setGamepadDeadzone(float deadzone);
    bool isGamepadButtonDown(int button) const;
    bool isGamepadButtonPressed(int button) const;
    bool isFocused() const { return focused_; }
    glm::vec2 mouseDelta() const { return mouseDelta_; }
    bool isMouseButtonDown(int button) const;
    bool isMouseButtonPressed(int button) const;

    // Debe renovarse cada fotograma; finishFrame() libera la captura si nadie la solicita.
    void requestCursorCapture() { captureRequested_ = true; }

private:
    GLFWwindow* window_;
    std::array<bool, GLFW_KEY_LAST + 1> current_{};
    std::array<bool, GLFW_KEY_LAST + 1> previous_{};
    glm::vec2 mouseDelta_{0.0f};
    std::array<bool, GLFW_MOUSE_BUTTON_LAST + 1> mouseButtons_{};
    std::array<bool, GLFW_MOUSE_BUTTON_LAST + 1> previousMouseButtons_{};
    std::array<bool, GLFW_GAMEPAD_BUTTON_LAST + 1> gamepadButtons_{};
    std::array<bool, GLFW_GAMEPAD_BUTTON_LAST + 1> previousGamepadButtons_{};
    glm::vec2 leftStick_{0.0f};
    glm::vec2 rightStick_{0.0f};
    float gamepadDeadzone_ = 0.18f;
    double lastX_ = 0.0;
    double lastY_ = 0.0;
    bool focused_ = false;
    bool cursorCaptured_ = false;
    bool captureRequested_ = false;

    void setCursorCaptured(bool capture);
    static bool isValidKey(int key);
    glm::vec2 applyStickDeadzone(float x, float y) const;
};
