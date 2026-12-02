#include "core/Input.h"

// ==============================
// Constructor y destructor
// ==============================
Input::Input(GLFWwindow* window) : window_(window) {
    glfwGetCursorPos(window_, &lastX_, &lastY_);
}

Input::~Input() {
    setCursorCaptured(false);
}

// ==============================
// Actualización de entrada
// ==============================
void Input::update() {
    // Guardar el estado anterior para detectar nuevas pulsaciones
    previous_ = current_;
    focused_ = glfwGetWindowAttrib(window_, GLFW_FOCUSED) == GLFW_TRUE;
    captureRequested_ = false;
    mouseDelta_ = glm::vec2(0.0f);

    if (!focused_) {
        current_.fill(false);
        mouseButtons_.fill(false);
        setCursorCaptured(false);
        return;
    }

    for (int key = GLFW_KEY_SPACE; key <= GLFW_KEY_LAST; ++key)
        current_[key] = glfwGetKey(window_, key) == GLFW_PRESS;
    for (int button = 0; button <= GLFW_MOUSE_BUTTON_LAST; ++button)
        mouseButtons_[button] = glfwGetMouseButton(window_, button) == GLFW_PRESS;

    double x, y;
    glfwGetCursorPos(window_, &x, &y);
    if (cursorCaptured_)
        mouseDelta_ = glm::vec2(static_cast<float>(x - lastX_), static_cast<float>(y - lastY_));
    lastX_ = x;
    lastY_ = y;
}

void Input::finishFrame() {
    setCursorCaptured(captureRequested_ && focused_);
}

// ==============================
// Consultas de teclado y ratón
// ==============================
bool Input::isKeyDown(int key) const {
    return isValidKey(key) && current_[key];
}

bool Input::isKeyPressed(int key) const {
    return isValidKey(key) && current_[key] && !previous_[key];
}

bool Input::isMouseButtonDown(int button) const {
    return button >= 0 && button <= GLFW_MOUSE_BUTTON_LAST && mouseButtons_[button];
}

bool Input::isValidKey(int key) {
    return key >= GLFW_KEY_SPACE && key <= GLFW_KEY_LAST;
}

// ==============================
// Captura del cursor
// ==============================
void Input::setCursorCaptured(bool capture) {
    if (capture == cursorCaptured_) return;
    cursorCaptured_ = capture;
    glfwSetInputMode(window_, GLFW_CURSOR, capture ? GLFW_CURSOR_DISABLED : GLFW_CURSOR_NORMAL);
    // Cambiar el modo puede recolocar el cursor: reiniciar evita un salto.
    glfwGetCursorPos(window_, &lastX_, &lastY_);
    mouseDelta_ = glm::vec2(0.0f);
}
