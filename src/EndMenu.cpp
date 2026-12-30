#include "EndMenu.h"
#include "Game.h"

EndMenu::EndMenu(const std::string &result) : UIScreen("media/ui/end.rml") {
    setText("result", result);

    onClick("menu", [] {
        Game::Instance() -> changeState(Enumeration::State::MenuState);
    });

    onClick("quit", [] {
        Window::Instance() -> close();
    });
}
