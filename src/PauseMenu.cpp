#include "PauseMenu.h"
#include "Game.h"

PauseMenu::PauseMenu() : UIScreen("media/ui/pause.rml") {
    onClick("resume", [] {
        Game::Instance() -> getGameState() -> cleanGamePaused();
    });

    onClick("menu", [] {
        Game::Instance() -> changeState(Enumeration::State::MenuState);
    });

    onClick("quit", [] {
        Window::Instance() -> close();
    });
}
