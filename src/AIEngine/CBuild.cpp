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
        bool needHouse = ia -> getLimitReached();
        if (ia -> getMaxPeople() != 200) needHouse = false; //El maximo?
        if (ia -> getMaxPeople() / ia -> getCityLevel() >= 0.2) needHouse = false;
        return needHouse || tree -> calculateCitizensRate() < tree -> getCitizensThreshold();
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
