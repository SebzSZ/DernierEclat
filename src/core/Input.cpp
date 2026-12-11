#include "core/Input.h"

#include <algorithm>
#include <cmath>

Input::Input(GLFWwindow* window) : window_(window) {
    // Conserva pulsaciones breves hasta consultarlas en el siguiente muestreo.
    glfwSetInputMode(window_, GLFW_STICKY_KEYS, GLFW_TRUE);
    glfwSetInputMode(window_, GLFW_STICKY_MOUSE_BUTTONS, GLFW_TRUE);
    glfwGetCursorPos(window_, &lastX_, &lastY_);
}

Input::~Input() {
    setCursorCaptured(false);
}

void Input::update() {
    previous_ = current_;
    previousMouseButtons_ = mouseButtons_;
    previousGamepadButtons_ = gamepadButtons_;
    focused_ = glfwGetWindowAttrib(window_, GLFW_FOCUSED) == GLFW_TRUE;
    // Protocolo del fotograma: update(), comportamientos y finishFrame().
    // La captura debe solicitarse de nuevo; si nadie la pide, se libera al terminar.
    captureRequested_ = false;
    mouseDelta_ = glm::vec2(0.0f);

    if (!focused_) {
        current_.fill(false);
        mouseButtons_.fill(false);
        gamepadButtons_.fill(false);
        leftStick_ = glm::vec2(0.0f);
        rightStick_ = glm::vec2(0.0f);
        setCursorCaptured(false);
        return;
    }

    for (int key = GLFW_KEY_SPACE; key <= GLFW_KEY_LAST; ++key)
        current_[key] = glfwGetKey(window_, key) == GLFW_PRESS;
    for (int button = 0; button <= GLFW_MOUSE_BUTTON_LAST; ++button)
        mouseButtons_[button] = glfwGetMouseButton(window_, button) == GLFW_PRESS;

    gamepadButtons_.fill(false);
    leftStick_ = glm::vec2(0.0f);
    rightStick_ = glm::vec2(0.0f);
    for (int joystick = GLFW_JOYSTICK_1; joystick <= GLFW_JOYSTICK_LAST; ++joystick) {
        GLFWgamepadstate state;
        if (!glfwJoystickIsGamepad(joystick) || !glfwGetGamepadState(joystick, &state))
            continue;

        for (int button = 0; button <= GLFW_GAMEPAD_BUTTON_LAST; ++button)
            gamepadButtons_[button] = state.buttons[button] == GLFW_PRESS;
        leftStick_ = applyStickDeadzone(state.axes[GLFW_GAMEPAD_AXIS_LEFT_X],
                                        state.axes[GLFW_GAMEPAD_AXIS_LEFT_Y]);
        rightStick_ = applyStickDeadzone(state.axes[GLFW_GAMEPAD_AXIS_RIGHT_X],
                                         state.axes[GLFW_GAMEPAD_AXIS_RIGHT_Y]);
        break;
    }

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

bool Input::isMouseButtonPressed(int button) const {
    return button >= 0 && button <= GLFW_MOUSE_BUTTON_LAST && mouseButtons_[button] &&
           !previousMouseButtons_[button];
}

bool Input::isGamepadButtonDown(int button) const {
    return button >= 0 && button <= GLFW_GAMEPAD_BUTTON_LAST && gamepadButtons_[button];
}

void Input::setGamepadDeadzone(float deadzone) {
    gamepadDeadzone_ = std::clamp(deadzone, 0.0f, 0.99f);
}

bool Input::isGamepadButtonPressed(int button) const {
    return button >= 0 && button <= GLFW_GAMEPAD_BUTTON_LAST && gamepadButtons_[button] &&
           !previousGamepadButtons_[button];
}

glm::vec2 Input::applyStickDeadzone(float x, float y) const {
    const float magnitude = std::sqrt(x * x + y * y);
    if (magnitude <= gamepadDeadzone_)
        return glm::vec2(0.0f);

    const float scaledMagnitude = std::min((magnitude - gamepadDeadzone_) / (1.0f - gamepadDeadzone_), 1.0f);
    return glm::vec2(x, y) * (scaledMagnitude / magnitude);
}

void Input::setCursorCaptured(bool capture) {
    if (capture == cursorCaptured_) return;
    cursorCaptured_ = capture;
    glfwSetInputMode(window_, GLFW_CURSOR, capture ? GLFW_CURSOR_DISABLED : GLFW_CURSOR_NORMAL);
    // Cambiar el modo puede recolocar el cursor: reiniciar evita un salto.
    glfwGetCursorPos(window_, &lastX_, &lastY_);
    mouseDelta_ = glm::vec2(0.0f);
}
