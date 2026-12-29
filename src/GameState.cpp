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

    if (gamePaused) {
        pauseMenu -> update();
    } else if (Hud::Instance() -> getPopUpOpen()) {
        IO::Instance() -> getMouse() -> changeCustomIcon(0);
        if (escape) Hud::Instance() -> hidePopup();
    } else {
        map -> Input();

        if (escape) {
            IO::Instance() -> getMouse() -> changeCustomIcon(0);
            pauseMenu = new PauseMenu();
            Window::Instance() -> setGUI();
            pauseMenu -> setHUDEvents();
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

		//Resize trigger
        Window::Instance()->setResizeCallback([&](i32 newWidth, i32 newHeight) {
			//std::cout << "Resized to (" << newWidth << "," << newHeight << ")" << std::endl;
		});
    }
    //fps count goes after game logic to see how long it took to go through the logic
    Window::Instance() -> calculateFramerate();
}

void GameState::Render() {

}

void GameState::CleanUp() {
    cleanGamePaused();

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