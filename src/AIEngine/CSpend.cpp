#include "CSpend.h"
#include "../IA.h"

CSpend::CSpend(Action* relatedAction, std::string _type, i32 _metal, i32 _crystal, std::string _name) : Condition(relatedAction) {
    type = _type;
    name = _name.empty() ? _type : _name;
    metal = _metal;
    crystal = _crystal;
}

CSpend::~CSpend() {

}

Enumeration::BehaviourState CSpend::Update() {
    if (!isNeeded()) return Enumeration::BehaviourState::Failure;

    IA *ia = IA::Instance();
    if (!ia -> isSolvent(metal, crystal, getCitizensCost())) {
        if (askForMissing()) return Enumeration::BehaviourState::Failure;
        ia -> setChoiceIndex(getChoice());
        ia -> getRootNode() -> setPriority(this);
        return Enumeration::BehaviourState::Success;
    }

    if (action -> Update(type) != Enumeration::BehaviourState::Success) return Enumeration::BehaviourState::Failure;
    ia -> setChoiceIndex(getChoice());
    ia -> getRootNode() -> setPriority(nullptr);
    return Enumeration::BehaviourState::Success;
}

bool CSpend::askForMissing() {
    IA *ia = IA::Instance();
    BuildingManager *buildings = ia -> getBuildingManager();
    if (crystal > ia -> crystalAmount && buildings -> getAmount("Quarry") + buildings -> getUnfinishedAmount("Quarry") == 0) {
        ia -> getTree() -> setRequireCrystal(true);
        return true;
    }
    // Nobody else can come until there are more houses
    if (getCitizensCost() > ia -> getCitizens() && ia -> getLimitReached() && buildings -> getUnfinishedAmount("House") == 0) {
        ia -> getTree() -> setRequireCitizens(true);
        return true;
    }
    return false;
}

i32 CSpend::getCitizensCost() {
    return 0;
}

const std::string &CSpend::getName() const {
    return name;
}
