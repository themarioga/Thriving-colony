#include "Keyboard.h"

#include <GraphicEngine/Window.h>
#include <IOEngine/IO.h>
#include <UIEngine/UI.h>

/// ==============================
/// Keyboard
/// ==============================
Keyboard::Keyboard() {
    GLFWwindow *window = Window::Instance() -> getWindow();

    for (i32 i = 0; i <= GLFW_KEY_LAST;i++) {
        keyState[i] = Enumeration::UP;
    }

    glfwSetKeyCallback(window,
        [](GLFWwindow *w, i32 key, i32 scancode, i32 action, i32 mods) {
            Window::Instance() -> getGUIEnvironment() -> keyCallbackEvent(key, scancode, action, mods);
            UI::Instance() -> keyEvent(key, action, mods);
            // The keys that GLFW does not know, like some multimedia ones, are -1
            if (key < 0 || key > GLFW_KEY_LAST) return;
            Keyboard *s = IO::Instance() -> getKeyboard();
#ifdef UIDEBUG
            if (key == GLFW_KEY_F8 && action == GLFW_PRESS) UI::Instance() -> toggleDebugger();
#endif
            // Key actions
            if (action == GLFW_PRESS) {
                s -> keyState[key] = Enumeration::PRESSED;
            } else if (action == GLFW_RELEASE) {
                s -> keyState[key] = Enumeration::RELEASED;
            } else if (action == GLFW_REPEAT) {
                s -> keyState[key] = Enumeration::DOWN;
            }
        }
    );
}

Keyboard::~Keyboard() {

}

/// ==============================
/// Event functions
/// ==============================
bool Keyboard::keyPressed(i32 keycode) {
    if (keyState[(i32)keycode] == Enumeration::PRESSED || keyState[(i32)keycode] == Enumeration::DOWN) {
        return true;
    } else {
        return false;
    }
}

bool Keyboard::keyReleased(i32 keycode) {
    if (keyState[(i32)keycode] == Enumeration::RELEASED) {
        return true;
    } else {
        return false;
    }
}

bool Keyboard::keyRepeat(i32 keycode) {
    if (keyState[(i32)keycode] == Enumeration::DOWN) {
        return true;
    } else {
        return false;
    }
}