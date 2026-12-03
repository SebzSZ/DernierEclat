#pragma once

#include <array>
#include <GLFW/glfw3.h>
#include <glm/vec2.hpp>

class Input {
public:
    // ==============================
    // Constructor y destructor
    // ==============================
    // Inicialización de la entrada.
    explicit Input(GLFWwindow* window);
    Input(const Input&) = delete;
    Input& operator=(const Input&) = delete;
    ~Input();

    // ==============================
    // Actualización de entrada
    // ==============================
    // Actualiza el estado de entrada del teclado y del ratón.
    void update();
    void finishFrame();

    // ==============================
    // Consultas de teclado y ratón
    // ==============================
    // Down consulta el estado sostenido; Pressed detecta la transición de este fotograma.
    bool isKeyDown(int key) const;
    bool isKeyPressed(int key) const;
    bool isFocused() const { return focused_;}
    glm::vec2 mouseDelta() const { return mouseDelta_; }
    bool isMouseButtonDown(int button) const;
    bool isMouseButtonPressed(int button) const;

    // Debe renovarse cada fotograma; finishFrame() libera la captura si nadie la solicita.
    void requestCursorCapture() { captureRequested_ = true; }

private:
    // ==============================
    // Estado interno
    // ==============================
    GLFWwindow* window_;
    std::array<bool, GLFW_KEY_LAST + 1> current_{};
    std::array<bool, GLFW_KEY_LAST + 1> previous_{};
    glm::vec2 mouseDelta_{0.0f};
    std::array<bool, GLFW_MOUSE_BUTTON_LAST + 1> mouseButtons_{};
    std::array<bool, GLFW_MOUSE_BUTTON_LAST + 1> previousMouseButtons_{};
    double lastX_ = 0.0;
    double lastY_ = 0.0;
    bool focused_ = false;
    bool cursorCaptured_ = false;
    bool captureRequested_ = false;

    void setCursorCaptured(bool capture);
    static bool isValidKey(int key);
};