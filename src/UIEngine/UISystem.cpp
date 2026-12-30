#include "UISystem.h"
#include <Language.h>

#include <GLFW/glfw3.h>
#include <iostream>

double UISystem::GetElapsedTime() {
    return glfwGetTime();
}

int UISystem::TranslateString(Rml::String &translated, const Rml::String &text) {
    translated = text;

    // The spaces and new lines around it are not part of the text
    const char *spaces = " \t\r\n";
    const std::size_t begin = text.find_first_not_of(spaces);
    if (begin == Rml::String::npos) return 0;
    const std::size_t length = text.find_last_not_of(spaces) - begin + 1;

    const Rml::String original = text.substr(begin, length);
    const Rml::String result = tr(original);
    if (result == original) return 0;

    translated.replace(begin, length, result);
    return 1;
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
