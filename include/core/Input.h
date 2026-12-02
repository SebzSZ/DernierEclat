#pragma once

#include <array>
#include <GLFW/glfw3.h> 
#include <glm/vec2.hpp>

class Input {
public:
    // ==============================
    // Constructor y destructor
    // ==============================
    explicit Input(GLFWwindow* window);
    Input(const Input&) = delete;
    Input& operator=(const Input&) = delete;
    ~Input();

    // ==============================
    // Actualización de entrada
    // ==============================
    void update();
    void finishFrame();

    // ==============================
    // Consultas de teclado y ratón
    // ==============================
    bool isKeyDown(int key) const;
    bool isKeyPressed(int key) const;
    bool isMouseButtonDown(int button) const;
    bool isFocused() const { return focused_;}
    glm::vec2 mouseDelta() const { return mouseDelta_; }

    // ==============================
    // Captura temporal del cursor
    // ==============================
    void requestCursorCapture() { captureRequested_ = true; }

private:
    // ==============================
    // Estado interno
    // ==============================
    GLFWwindow* window_;
    std::array<bool, GLFW_KEY_LAST + 1> current_{};
    std::array<bool, GLFW_KEY_LAST + 1> previous_{};
    std::array<bool, GLFW_MOUSE_BUTTON_LAST + 1> mouseButtons_{};
    glm::vec2 mouseDelta_{0.0f};
    double lastX_ = 0.0;
    double lastY_ = 0.0;
    bool focused_ = false;
    bool cursorCaptured_ = false;
    bool captureRequested_ = false;

    void setCursorCaptured(bool capture);
    static bool isValidKey(int key);
};