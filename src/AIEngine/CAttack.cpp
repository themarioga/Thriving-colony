#include "CAttack.h"
#include "../IA.h"
#include "../Map.h"

CAttack::CAttack(Action* relatedAction) : Condition(relatedAction) {

}

CAttack::~CAttack() {
    
}

Enumeration::BehaviourState CAttack::Update() {
    if (IA::Instance() -> getTree() -> readyToAttack() && !IA::Instance() -> getUnitManager() -> isHallEmpty()) {
        IA::Instance() -> setChoiceIndex(Enumeration::IAChoices::Attacking);
        action -> Update();
        return Enumeration::BehaviourState::Success;
    } else {
        return Enumeration::BehaviourState::Failure;
    }
}