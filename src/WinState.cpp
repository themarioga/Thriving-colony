#include "WinState.h"
#include "Map.h"

WinState::WinState() : State() {

}

WinState::~WinState() {
	//CleanUp
}

void WinState::Init() {
    hud = new EndMenu(Map::Instance() -> isTutorial() ? "Tutorial completed" : "Victory");
}

void WinState::Input() {
	
}

void WinState::Update() {
    
}

void WinState::Render() {

}

void WinState::CleanUp() {
    delete hud;
	hud = nullptr;
}