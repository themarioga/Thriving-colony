#include "CBuild.h"
#include "../IA.h"

CBuild::CBuild(Action* relatedAction, std::string buildingType, i32 metalCost, i32 crystalCost, std::string name)
    : CSpend(relatedAction, buildingType, metalCost, crystalCost, name) {

}

CBuild::~CBuild() {

}

bool CBuild::isNeeded() {
    IA *ia = IA::Instance();
    BehaviourTree *tree = ia -> getTree();

    // Their crystal takes long to get. The first soldier can not wait for it
    if ((name == "Barn" || name == "Workshop") && ia -> getUnitManager() -> getTotalTroopAmount() == 0) return false;
    if (name == "Barn") return tree -> isMissing("Barn") && ia -> getCityLevel() >= tree -> barnMilestone;
    if (name == "Barrack") return tree -> isMissing("Barrack");
    if (name == "DefenseBarrack") return ia -> getUnderAttack() && tree -> isMissing("Barrack");
    if (name == "Workshop") return tree -> isMissing("Workshop") && ia -> getCityLevel() >= tree -> workshopMilestone;

    const bool unhappy = ia -> getHappiness() < tree -> getHappinessThreshold();
    if (name == "Hospital") return unhappy && ia -> getCityLevel() >= tree -> getHospitalMilestone();
    if (name == "Market") return unhappy && ia -> getCityLevel() >= tree -> getMarketMilestone();
    if (name == "School") return unhappy;

    // getShortOnCrystal is also true when something requires crystal, whatever the level of the city is
    if (name == "Quarry") return tree -> getRequireCrystal() || (tree -> getShortOnCrystal() && ia -> getCityLevel() >= tree -> getQuarryMilestone());
    if (name == "Siderurgy") return tree -> getShortOnMetal();

    if (name == "LastChoiceHouse") return true;
    if (name == "House") {
        if (tree -> getRequireCitizens()) return true;
        // The city is full, and there are no more houses on the way
        if (ia -> getLimitReached() && ia -> getBuildingManager() -> getUnfinishedAmount("House") == 0) return true;
        return tree -> calculateCitizensRate() < tree -> getCitizensThreshold();
    }
    return false;
}

Enumeration::IAChoices CBuild::getChoice() {
    if (type == "Barn") return Enumeration::IAChoices::BuildBarn;
    if (type == "Barrack") return Enumeration::IAChoices::BuildBarrack;
    if (type == "Workshop") return Enumeration::IAChoices::BuildWorkshop;
    if (type == "Hospital") return Enumeration::IAChoices::BuildHospital;
    if (type == "Market") return Enumeration::IAChoices::BuildMarket;
    if (type == "School") return Enumeration::IAChoices::BuildSchool;
    if (type == "Quarry") return Enumeration::IAChoices::BuildQuarry;
    if (type == "Siderurgy") return Enumeration::IAChoices::BuildSiderurgy;
    return Enumeration::IAChoices::BuildHome;
}
