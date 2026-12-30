#include "UISystem.h"

#include <GLFW/glfw3.h>
#include <iostream>

double UISystem::GetElapsedTime() {
    return glfwGetTime();
}

bool UISystem::LogMessage(Rml::Log::Type type, const Rml::String &message) {
    switch (type) {
        case Rml::Log::LT_ERROR:
        case Rml::Log::LT_ASSERT:
            std::cerr << "Error de la interfaz: " << message << std::endl;
        break;
        case Rml::Log::LT_WARNING:
            std::cerr << "Aviso de la interfaz: " << message << std::endl;
        break;
        default:
#ifdef UIDEBUG
            std::cout << "Info de la interfaz: " << message << std::endl;
#endif
        break;
    }
    return true;
}

void UISystem::SetMouseCursor(const Rml::String &) {

}
