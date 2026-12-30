#include "MenuState.h"
#include <SoundEngine/SoundSystem.h>

MenuState::MenuState() : State() {
    
}

MenuState::~MenuState() {
	//CleanUp
}

void MenuState::Init() {
    hud = new StartMenu();

    SoundSystem::Instance() -> stopMusicEvent();
    SoundSystem::Instance() -> playMusicEvent("MenuMusic");
}

void MenuState::Input() {
	
}

void MenuState::Update() {
    
}

void MenuState::Render() {

}

void MenuState::CleanUp() {
    delete hud;
	hud = nullptr;
}