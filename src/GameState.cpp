#include "GameState.h"
#include "Game.h"

GameState::GameState() : State() {
    map = Map::Instance();

    gamePaused = false;
    escapeKeyHeld = false;
    pauseMenu = nullptr;
}

GameState::~GameState() {
    //Clean Up
} 

void GameState::Init() {
    //Load map
    map -> Init();
    SoundSystem::Instance() -> stopMusicEvent();
    SoundSystem::Instance() -> playMusicEvent("GameMusic");
}

void GameState::Input() {
    // Once each time that the key is pressed, even if it is held
    bool escapeKey = IO::Instance() -> getKeyboard() -> keyPressed(GLFW_KEY_ESCAPE); //ToDo: fachada
    bool escape = escapeKey && !escapeKeyHeld;
    escapeKeyHeld = escapeKey;

    if (gamePaused) return;

    if (Hud::Instance() -> getPopUpOpen()) {
        IO::Instance() -> getMouse() -> changeCustomIcon(0);
        map -> getCamera() -> stopRotating();
        if (escape) Hud::Instance() -> hidePopup();
    } else {
        map -> Input();

        if (escape) {
            IO::Instance() -> getMouse() -> changeCustomIcon(0);
            // While the game is paused, the camera does not know if the button is released
            map -> getCamera() -> stopRotating();
            pauseMenu = new PauseMenu();
            gamePaused = true;
            IO::Instance() -> setTimersPaused(true);
        }
    }
}

void GameState::Update() {
    if (gamePaused == false) {
        //Update map
        map -> Update();

        //ToDo: NEW SOUND SYSTEM
        //SoundSystem::Instance() -> playMusicEvent("GameMusic");
        //SoundSystem::Instance() -> update();
    }
    //fps count goes after game logic to see how long it took to go through the logic
    Window::Instance() -> calculateFramerate();
}

void GameState::Render() {

}

void GameState::CleanUp() {
    cleanGamePaused();
    map -> getCamera() -> stopRotating();

    map -> CleanUp();
}

void GameState::cleanGamePaused() {
    gamePaused = false;
    IO::Instance() -> setTimersPaused(false);
    delete pauseMenu;
    pauseMenu = nullptr;
}

Map *GameState::getMap(){
	return map;
}