#include "WinState.h"

WinState::WinState() : State() {

}

WinState::~WinState() {
	//CleanUp
}

void WinState::Init() {
    hud = new EndMenu("Victory");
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