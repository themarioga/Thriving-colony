#include "CRetreat.h"
#include "../IA.h"

CRetreat::CRetreat(Action* relatedAction) : Condition(relatedAction) {
    
}

CRetreat::~CRetreat() {

}

Enumeration::BehaviourState CRetreat::Update() {
    // It costs nothing, so the rest of the tree goes on. The action knows which ones have to come back
    if (action -> Update() == Enumeration::BehaviourState::Success) {
        IA::Instance() -> setChoiceIndex(Enumeration::IAChoices::RetractingTroops);
    }
    return Enumeration::BehaviourState::Failure;
}
