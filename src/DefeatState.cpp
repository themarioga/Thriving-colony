#include "DefeatState.h"

DefeatState::DefeatState() : State() {

}

DefeatState::~DefeatState() {
    //CleanUp
}

void DefeatState::Init() {
    hud = new EndMenu("Defeat");
}

void DefeatState::Input() {
	
}

void DefeatState::Update() {
    
}

void DefeatState::Render() {

}

void DefeatState::CleanUp() {
    delete hud;
	hud = nullptr;
}