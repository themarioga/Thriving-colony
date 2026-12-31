#include "IA.h"
#include "Game.h"
#include <WorldEngine/WorldGeometry.h>

#include "GraphicEngine/Window.h"
#include "Human.h"
#include "Map.h"
#include "AIEngine/CAttack.h"
#include "AIEngine/CBuild.h"
#include "AIEngine/CDeployTroops.h"
#include "AIEngine/CRecruit.h"
#include "AIEngine/CRetreat.h"
#include "AIEngine/AAttack.h"
#include "AIEngine/ABuild.h"
#include "AIEngine/ADeployTroops.h"
#include "AIEngine/ARecruit.h"
#include "AIEngine/ARetreat.h"

IA* IA::instance = 0;

IA* IA::Instance() {
    if (instance == 0) {
        instance = new IA();
    }
    return instance;
}

IA::IA() : Player(Enumeration::Team::IA) {
    
}

IA::~IA() {
    delete tree;
    delete buildings;
    delete units;
    choices -> clear();
    delete choices;
    delete rootNode;
    delete updateFastTimer;
    delete updateSlowTimer;
}

void IA::Init(std::string _race) {
    Player::Init();

    happinessInComing = 0;
    cityLevelInComing = 0;
    armyLevelInComing = 0;
	maxPeopleInComing = 0;

    buildings = new BuildingManager(Enumeration::Team::IA, _race);
    units = new UnitManager(Enumeration::Team::IA, _race);

    // Choose a behaviour
    chooseBehaviour();
    // Create a behaviour and a root node and set them up according to the behaviour
    tree = new BehaviourTree();
    tree -> init(behaviour);

    // Choices for the debugging system
    choiceIndex = 0;
    initializeChoices();

    updateFastTimer = new Timer(1.00, true);
	updateFastTimer -> setCallback([&]() {
		rootNode -> Update();
		updateFastTimer -> restart();
		updateSlowTimer -> restart();
	});
    updateSlowTimer = new Timer(1.00, true);
	updateSlowTimer -> setCallback([&]() {
		rootNode -> Update();
		updateFastTimer -> restart();
		updateSlowTimer -> restart();
	});
}

void IA::Input() {
	buildings -> testRaycastCollisions();
	units -> testRaycastCollisions();
}

void IA::Update() {
	Player::Update();
    buildings -> updateBuildings();
    units -> updateUnitManager();
    Vector3<f32> tarPos = Map::Instance() -> getCamera() -> getTargetPosition();
    Vector2<f32> IAPos = hallPosition.toVector2();

    if (((IAPos . x + 2000 > tarPos.x && IAPos . x - 2000 < tarPos.x) && (IAPos . y + 2000 > tarPos.z && IAPos . y - 2000 < tarPos.z)) || underAttack) {
        if (updateSlowTimer -> isRunning() && !updateFastTimer -> isRunning()) {
			updateSlowTimer -> stop();
			updateFastTimer -> restart();
		}
    } else {
		if (!updateSlowTimer -> isRunning() && updateFastTimer->isRunning()) {
			updateSlowTimer -> restart();
			updateFastTimer -> stop();
		}
	}
}

void IA::CleanUp() {
    // Its timers use the buildings and the units
    Player::CleanUp();

    delete tree;
    // Add a method to clean the cells the buildings inahbit
    delete buildings;
    delete units;
    choices -> clear();
    delete choices;
    delete updateFastTimer;
    delete updateSlowTimer;
    delete rootNode;
}

BehaviourTree* IA::getTree() {
    return tree;
}

bool IA::determinatePositionBuilding(const Box2D& buildingHitbox, Vector2<f32>& position) const {
    WorldGeometry *world = WorldGeometry::Instance();
    const Vector2<f32> hall = hallPosition.toVector2();
    Cell *cell = world -> getValidCell(hall, hall, buildingHitbox, true);
    if (cell == nullptr) return false;
    // The one that getValidCell has checked, that is not always the center of the cell
    position = world -> correctBuildingPosition(cell -> getPosition(), buildingHitbox);
    return true;
}

bool IA::getUnderAttack() {
    underAttack = getAttacker() != nullptr;
    return underAttack;
}

Unit* IA::getAttacker() {
    Unit *attacker = nullptr;
    f32 nearest = DEFENSE_RANGE;
    std::map<i32, Unit*> *enemies = Human::Instance() -> getUnitManager() -> getInMapTroops();
    for (std::map<i32, Unit*>::iterator it = enemies -> begin(); it != enemies -> end(); ++it) {
        const f32 distance = getDistanceToHall(it -> second -> getPosition());
        if (distance <= nearest) {
            attacker = it -> second;
            nearest = distance;
        }
    }
    return attacker;
}

f32 IA::getDistanceToHall(Vector2<f32> position) const {
    return std::hypot(position.x - hallPosition.x, position.y - hallPosition.z);
}

void IA::chooseBehaviour() {
    // Randomize the seed
    srand(time(nullptr));
    // Determine a number between 0 and 4, the number of possible behaviours for the AI to choose
    behaviour = (Enumeration::IABehaviour)(rand() % (4-0 + 1) + 0);
    behaviour = Enumeration::IABehaviour::VeryHappy;
    switch (behaviour) {
        case Enumeration::IABehaviour::VeryHappy:
            chosenBehaviour = "Very happy";
            veryHappyBehaviour();
        break;
        case Enumeration::IABehaviour::Happy: 
            chosenBehaviour = "Happy";   
            happyBehaviour(); 
        break;
        case Enumeration::IABehaviour::Neutral:
            chosenBehaviour = "Neutral"; 
            neutralBehaviour();
        break;
        case Enumeration::IABehaviour::Unhappy: 
            chosenBehaviour = "Unhappy";
            unhappyBehaviour();
        break;
        case Enumeration::IABehaviour::VeryUnhappy: 
            chosenBehaviour = "Very unhappy";
            veryUnhappyBehaviour();
        break;
    }
}

void IA::veryHappyBehaviour() {
    std::vector<Behaviour*> auxroot;

    //Defend
    std::vector<Behaviour*> auxdef;
    auxdef.push_back(new CRetreat(new ARetreat()));
    auxdef.push_back(new CDeployTroops(new ADeployTroops()));
    std::vector<Behaviour*> aux1;
    aux1.push_back(new CBuild(new ABuild(), "Barrack", buildings->getBuildingData("Barrack").metalCost, buildings->getBuildingData("Barrack").crystalCost, "DefenseBarrack"));
    aux1.push_back(new CRecruit(new ARecruit(), "StandardM", units->getUnitData("StandardM").metalCost, units->getUnitData("StandardM").crystalCost, "DefenseStandardM"));
    auxdef.push_back(new Selector(aux1));
    auxroot.push_back(new Selector(auxdef));

    //Attack
    std::vector<Behaviour*> auxat;
    auxat.push_back(new CAttack(new AAttack()));
    auxroot.push_back(new Selector(auxat));

    //City
    std::vector<Behaviour*> auxcity;
    //Services
    std::vector<Behaviour*> auxser;
    auxser.push_back(new CBuild(new ABuild(), "Hospital", buildings->getBuildingData("Hospital").metalCost, buildings->getBuildingData("Hospital").crystalCost));
    auxser.push_back(new CBuild(new ABuild(), "Market", buildings->getBuildingData("Market").metalCost, buildings->getBuildingData("Market").crystalCost));
    auxser.push_back(new CBuild(new ABuild(), "School", buildings->getBuildingData("School").metalCost, buildings->getBuildingData("School").crystalCost));
    auxcity.push_back(new Selector(auxser));
    //Resources
    std::vector<Behaviour*> auxres;
    auxres.push_back(new CBuild(new ABuild(), "Quarry", buildings->getBuildingData("Quarry").metalCost, buildings->getBuildingData("Quarry").crystalCost));
    auxres.push_back(new CBuild(new ABuild(), "Siderurgy", buildings->getBuildingData("Siderurgy").metalCost, buildings->getBuildingData("Siderurgy").crystalCost));
    auxcity.push_back(new Selector(auxres));
    //Houses
    auxcity.push_back(new CBuild(new ABuild(), "House", buildings->getBuildingData("House").metalCost, buildings->getBuildingData("House").crystalCost));
    //Army
    std::vector<Behaviour*> auxarmy;
    //Units
    std::vector<Behaviour*> auxunits;
    //Melees
    std::vector<Behaviour*> auxmel;
    auxmel.push_back(new CRecruit(new ARecruit(), "Idol", units->getUnitData("Idol").metalCost, units->getUnitData("Idol").crystalCost));
    auxmel.push_back(new CRecruit(new ARecruit(), "AdvancedM", units->getUnitData("AdvancedM").metalCost, units->getUnitData("AdvancedM").crystalCost));
    auxmel.push_back(new CRecruit(new ARecruit(), "StandardM", units->getUnitData("StandardM").metalCost, units->getUnitData("StandardM").crystalCost));
    auxunits.push_back(new Selector(auxmel));
    //Ranged
    std::vector<Behaviour*> auxran;
    auxran.push_back(new CRecruit(new ARecruit(), "AdvancedR", units->getUnitData("AdvancedR").metalCost, units->getUnitData("AdvancedR").crystalCost));
    auxran.push_back(new CRecruit(new ARecruit(), "StandardR", units->getUnitData("StandardR").metalCost, units->getUnitData("StandardR").crystalCost));
    auxunits.push_back(new Selector(auxran));
    //Siege
    std::vector<Behaviour*> auxsie;
    auxsie.push_back(new CRecruit(new ARecruit(), "Desintegrator", units->getUnitData("Desintegrator").metalCost, units->getUnitData("Desintegrator").crystalCost));
    auxsie.push_back(new CRecruit(new ARecruit(), "Launcher", units->getUnitData("Launcher").metalCost, units->getUnitData("Launcher").crystalCost));
    auxunits.push_back(new Selector(auxsie));
    auxarmy.push_back(new Selector(auxunits));
    //Buildings
    std::vector<Behaviour*> auxbuil;
    auxbuil.push_back(new CBuild(new ABuild(), "Barrack", buildings->getBuildingData("Barrack").metalCost, buildings->getBuildingData("Barrack").crystalCost));
    auxbuil.push_back(new CBuild(new ABuild(), "Barn", buildings->getBuildingData("Barn").metalCost, buildings->getBuildingData("Barn").crystalCost));
    auxbuil.push_back(new CBuild(new ABuild(), "Workshop", buildings->getBuildingData("Workshop").metalCost, buildings->getBuildingData("Workshop").crystalCost));
    auxarmy.push_back(new Selector(auxbuil));
    auxcity.push_back(new Selector(auxarmy));
    auxroot.push_back(new Selector(auxcity));

    //Last choice
    auxroot.push_back(new CBuild(new ABuild(), "House", buildings->getBuildingData("House").metalCost, buildings->getBuildingData("House").crystalCost, "LastChoiceHouse"));

    rootNode = new ActiveSelector(auxroot, 2);
}

void IA::happyBehaviour() {
    std::vector<Behaviour*> auxroot;

    //Defend
    std::vector<Behaviour*> auxdef;
    auxdef.push_back(new CRetreat(new ARetreat()));
    auxdef.push_back(new CDeployTroops(new ADeployTroops()));
    std::vector<Behaviour*> aux1;
    aux1.push_back(new CBuild(new ABuild(), "Barrack", buildings->getBuildingData("Barrack").metalCost, buildings->getBuildingData("Barrack").crystalCost, "DefenseBarrack"));
    aux1.push_back(new CRecruit(new ARecruit(), "StandardM", units->getUnitData("StandardM").metalCost, units->getUnitData("StandardM").crystalCost, "DefenseStandardM"));
    auxdef.push_back(new Selector(aux1));
    auxroot.push_back(new Selector(auxdef));

    //Attack
    std::vector<Behaviour*> auxat;
    auxat.push_back(new CAttack(new AAttack()));
    auxroot.push_back(new Selector(auxat));

    //City
    std::vector<Behaviour*> auxcity;
    //Houses
    auxcity.push_back(new CBuild(new ABuild(), "House", buildings->getBuildingData("House").metalCost, buildings->getBuildingData("House").crystalCost));
    //Services
    std::vector<Behaviour*> auxser;
    auxser.push_back(new CBuild(new ABuild(), "Hospital", buildings->getBuildingData("Hospital").metalCost, buildings->getBuildingData("Hospital").crystalCost));
    auxser.push_back(new CBuild(new ABuild(), "Market", buildings->getBuildingData("Market").metalCost, buildings->getBuildingData("Market").crystalCost));
    auxser.push_back(new CBuild(new ABuild(), "School", buildings->getBuildingData("School").metalCost, buildings->getBuildingData("School").crystalCost));
    auxcity.push_back(new Selector(auxser));
    //Resources
    std::vector<Behaviour*> auxres;
    auxres.push_back(new CBuild(new ABuild(), "Quarry", buildings->getBuildingData("Quarry").metalCost, buildings->getBuildingData("Quarry").crystalCost));
    auxres.push_back(new CBuild(new ABuild(), "Siderurgy", buildings->getBuildingData("Siderurgy").metalCost, buildings->getBuildingData("Siderurgy").crystalCost));
    auxcity.push_back(new Selector(auxres));
    //Army
    std::vector<Behaviour*> auxarmy;
    //Units
    std::vector<Behaviour*> auxunits;
    //Melees
    std::vector<Behaviour*> auxmel;
    auxmel.push_back(new CRecruit(new ARecruit(), "Idol", units->getUnitData("Idol").metalCost, units->getUnitData("Idol").crystalCost));
    auxmel.push_back(new CRecruit(new ARecruit(), "AdvancedM", units->getUnitData("AdvancedM").metalCost, units->getUnitData("AdvancedM").crystalCost));
    auxmel.push_back(new CRecruit(new ARecruit(), "StandardM", units->getUnitData("StandardM").metalCost, units->getUnitData("StandardM").crystalCost));
    auxunits.push_back(new Selector(auxmel));
    //Ranged
    std::vector<Behaviour*> auxran;
    auxran.push_back(new CRecruit(new ARecruit(), "AdvancedR", units->getUnitData("AdvancedR").metalCost, units->getUnitData("AdvancedR").crystalCost));
    auxran.push_back(new CRecruit(new ARecruit(), "StandardR", units->getUnitData("StandardR").metalCost, units->getUnitData("StandardR").crystalCost));
    auxunits.push_back(new Selector(auxran));
    //Siege
    std::vector<Behaviour*> auxsie;
    auxsie.push_back(new CRecruit(new ARecruit(), "Desintegrator", units->getUnitData("Desintegrator").metalCost, units->getUnitData("Desintegrator").crystalCost));
    auxsie.push_back(new CRecruit(new ARecruit(), "Launcher", units->getUnitData("Launcher").metalCost, units->getUnitData("Launcher").crystalCost));
    auxunits.push_back(new Selector(auxsie));
    auxarmy.push_back(new Selector(auxunits));
    //Buildings
    std::vector<Behaviour*> auxbuil;
    auxbuil.push_back(new CBuild(new ABuild(), "Barrack", buildings->getBuildingData("Barrack").metalCost, buildings->getBuildingData("Barrack").crystalCost));
    auxbuil.push_back(new CBuild(new ABuild(), "Barn", buildings->getBuildingData("Barn").metalCost, buildings->getBuildingData("Barn").crystalCost));
    auxbuil.push_back(new CBuild(new ABuild(), "Workshop", buildings->getBuildingData("Workshop").metalCost, buildings->getBuildingData("Workshop").crystalCost));
    auxarmy.push_back(new Selector(auxbuil));
    auxcity.push_back(new Selector(auxarmy));
    auxroot.push_back(new Selector(auxcity));
    
    //Last choice
    auxroot.push_back(new CBuild(new ABuild(), "House", buildings->getBuildingData("House").metalCost, buildings->getBuildingData("House").crystalCost, "LastChoiceHouse"));

    rootNode = new ActiveSelector(auxroot, 2);
}

void IA::neutralBehaviour() {
    std::vector<Behaviour*> auxroot;

    //Defend
    std::vector<Behaviour*> auxdef;
    auxdef.push_back(new CRetreat(new ARetreat()));
    auxdef.push_back(new CDeployTroops(new ADeployTroops()));
    std::vector<Behaviour*> aux1;
    aux1.push_back(new CBuild(new ABuild(), "Barrack", buildings->getBuildingData("Barrack").metalCost, buildings->getBuildingData("Barrack").crystalCost, "DefenseBarrack"));
    aux1.push_back(new CRecruit(new ARecruit(), "StandardM", units->getUnitData("StandardM").metalCost, units->getUnitData("StandardM").crystalCost, "DefenseStandardM"));
    auxdef.push_back(new Selector(aux1));
    auxroot.push_back(new Selector(auxdef));

    //Attack
    std::vector<Behaviour*> auxat;
    auxat.push_back(new CAttack(new AAttack()));
    auxroot.push_back(new Selector(auxat));

    //City
    std::vector<Behaviour*> auxcity;
    //Resources
    std::vector<Behaviour*> auxres;
    auxres.push_back(new CBuild(new ABuild(), "Quarry", buildings->getBuildingData("Quarry").metalCost, buildings->getBuildingData("Quarry").crystalCost));
    auxres.push_back(new CBuild(new ABuild(), "Siderurgy", buildings->getBuildingData("Siderurgy").metalCost, buildings->getBuildingData("Siderurgy").crystalCost));
    auxcity.push_back(new Selector(auxres));
    //Houses
    auxcity.push_back(new CBuild(new ABuild(), "House", buildings->getBuildingData("House").metalCost, buildings->getBuildingData("House").crystalCost));
    //Services
    std::vector<Behaviour*> auxser;
    auxser.push_back(new CBuild(new ABuild(), "Hospital", buildings->getBuildingData("Hospital").metalCost, buildings->getBuildingData("Hospital").crystalCost));
    auxser.push_back(new CBuild(new ABuild(), "Market", buildings->getBuildingData("Market").metalCost, buildings->getBuildingData("Market").crystalCost));
    auxser.push_back(new CBuild(new ABuild(), "School", buildings->getBuildingData("School").metalCost, buildings->getBuildingData("School").crystalCost));
    auxcity.push_back(new Selector(auxser));
    //Army
    std::vector<Behaviour*> auxarmy;
    //Units
    std::vector<Behaviour*> auxunits;
    //Melees
    std::vector<Behaviour*> auxmel;
    auxmel.push_back(new CRecruit(new ARecruit(), "Idol", units->getUnitData("Idol").metalCost, units->getUnitData("Idol").crystalCost));
    auxmel.push_back(new CRecruit(new ARecruit(), "AdvancedM", units->getUnitData("AdvancedM").metalCost, units->getUnitData("AdvancedM").crystalCost));
    auxmel.push_back(new CRecruit(new ARecruit(), "StandardM", units->getUnitData("StandardM").metalCost, units->getUnitData("StandardM").crystalCost));
    auxunits.push_back(new Selector(auxmel));
    //Ranged
    std::vector<Behaviour*> auxran;
    auxran.push_back(new CRecruit(new ARecruit(), "AdvancedR", units->getUnitData("AdvancedR").metalCost, units->getUnitData("AdvancedR").crystalCost));
    auxran.push_back(new CRecruit(new ARecruit(), "StandardR", units->getUnitData("StandardR").metalCost, units->getUnitData("StandardR").crystalCost));
    auxunits.push_back(new Selector(auxran));
    //Siege
    std::vector<Behaviour*> auxsie;
    auxsie.push_back(new CRecruit(new ARecruit(), "Desintegrator", units->getUnitData("Desintegrator").metalCost, units->getUnitData("Desintegrator").crystalCost));
    auxsie.push_back(new CRecruit(new ARecruit(), "Launcher", units->getUnitData("Launcher").metalCost, units->getUnitData("Launcher").crystalCost));
    auxunits.push_back(new Selector(auxsie));
    auxarmy.push_back(new Selector(auxunits));
    //Buildings
    std::vector<Behaviour*> auxbuil;
    auxbuil.push_back(new CBuild(new ABuild(), "Barrack", buildings->getBuildingData("Barrack").metalCost, buildings->getBuildingData("Barrack").crystalCost));
    auxbuil.push_back(new CBuild(new ABuild(), "Barn", buildings->getBuildingData("Barn").metalCost, buildings->getBuildingData("Barn").crystalCost));
    auxbuil.push_back(new CBuild(new ABuild(), "Workshop", buildings->getBuildingData("Workshop").metalCost, buildings->getBuildingData("Workshop").crystalCost));
    auxarmy.push_back(new Selector(auxbuil));
    auxcity.push_back(new Selector(auxarmy));
    auxroot.push_back(new Selector(auxcity));

    //Last choice
    auxroot.push_back(new CBuild(new ABuild(), "House", buildings->getBuildingData("House").metalCost, buildings->getBuildingData("House").crystalCost, "LastChoiceHouse"));

    rootNode = new ActiveSelector(auxroot, 2);
}

void IA::unhappyBehaviour() {
   std::vector<Behaviour*> auxroot;

    //Defend
    std::vector<Behaviour*> auxdef;
    auxdef.push_back(new CRetreat(new ARetreat()));
    auxdef.push_back(new CDeployTroops(new ADeployTroops()));
    std::vector<Behaviour*> aux1;
    aux1.push_back(new CBuild(new ABuild(), "Barrack", buildings->getBuildingData("Barrack").metalCost, buildings->getBuildingData("Barrack").crystalCost, "DefenseBarrack"));
    aux1.push_back(new CRecruit(new ARecruit(), "StandardM", units->getUnitData("StandardM").metalCost, units->getUnitData("StandardM").crystalCost, "DefenseStandardM"));
    auxdef.push_back(new Selector(aux1));
    auxroot.push_back(new Selector(auxdef));

    //Attack
    std::vector<Behaviour*> auxat;
    auxat.push_back(new CAttack(new AAttack()));
    auxroot.push_back(new Selector(auxat));

    //City
    std::vector<Behaviour*> auxcity;
    //Resources
    std::vector<Behaviour*> auxres;
    auxres.push_back(new CBuild(new ABuild(), "Quarry", buildings->getBuildingData("Quarry").metalCost, buildings->getBuildingData("Quarry").crystalCost));
    auxres.push_back(new CBuild(new ABuild(), "Siderurgy", buildings->getBuildingData("Siderurgy").metalCost, buildings->getBuildingData("Siderurgy").crystalCost));
    auxcity.push_back(new Selector(auxres));
    //Army
    std::vector<Behaviour*> auxarmy;
    //Units
    std::vector<Behaviour*> auxunits;
    //Melees
    std::vector<Behaviour*> auxmel;
    auxmel.push_back(new CRecruit(new ARecruit(), "Idol", units->getUnitData("Idol").metalCost, units->getUnitData("Idol").crystalCost));
    auxmel.push_back(new CRecruit(new ARecruit(), "AdvancedM", units->getUnitData("AdvancedM").metalCost, units->getUnitData("AdvancedM").crystalCost));
    auxmel.push_back(new CRecruit(new ARecruit(), "StandardM", units->getUnitData("StandardM").metalCost, units->getUnitData("StandardM").crystalCost));
    auxunits.push_back(new Selector(auxmel));
    //Ranged
    std::vector<Behaviour*> auxran;
    auxran.push_back(new CRecruit(new ARecruit(), "AdvancedR", units->getUnitData("AdvancedR").metalCost, units->getUnitData("AdvancedR").crystalCost));
    auxran.push_back(new CRecruit(new ARecruit(), "StandardR", units->getUnitData("StandardR").metalCost, units->getUnitData("StandardR").crystalCost));
    auxunits.push_back(new Selector(auxran));
    //Siege
    std::vector<Behaviour*> auxsie;
    auxsie.push_back(new CRecruit(new ARecruit(), "Desintegrator", units->getUnitData("Desintegrator").metalCost, units->getUnitData("Desintegrator").crystalCost));
    auxsie.push_back(new CRecruit(new ARecruit(), "Launcher", units->getUnitData("Launcher").metalCost, units->getUnitData("Launcher").crystalCost));
    auxunits.push_back(new Selector(auxsie));
    auxarmy.push_back(new Selector(auxunits));
    //Buildings
    std::vector<Behaviour*> auxbuil;
    auxbuil.push_back(new CBuild(new ABuild(), "Barrack", buildings->getBuildingData("Barrack").metalCost, buildings->getBuildingData("Barrack").crystalCost));
    auxbuil.push_back(new CBuild(new ABuild(), "Barn", buildings->getBuildingData("Barn").metalCost, buildings->getBuildingData("Barn").crystalCost));
    auxbuil.push_back(new CBuild(new ABuild(), "Workshop", buildings->getBuildingData("Workshop").metalCost, buildings->getBuildingData("Workshop").crystalCost));
    auxarmy.push_back(new Selector(auxbuil));
    auxcity.push_back(new Selector(auxarmy));
    //Houses
    auxcity.push_back(new CBuild(new ABuild(), "House", buildings->getBuildingData("House").metalCost, buildings->getBuildingData("House").crystalCost));
    //Services
    std::vector<Behaviour*> auxser;
    auxser.push_back(new CBuild(new ABuild(), "Hospital", buildings->getBuildingData("Hospital").metalCost, buildings->getBuildingData("Hospital").crystalCost));
    auxser.push_back(new CBuild(new ABuild(), "Market", buildings->getBuildingData("Market").metalCost, buildings->getBuildingData("Market").crystalCost));
    auxser.push_back(new CBuild(new ABuild(), "School", buildings->getBuildingData("School").metalCost, buildings->getBuildingData("School").crystalCost));
    auxcity.push_back(new Selector(auxser));
    auxroot.push_back(new Selector(auxcity));

    //Last choice
    auxroot.push_back(new CBuild(new ABuild(), "House", buildings->getBuildingData("House").metalCost, buildings->getBuildingData("House").crystalCost, "LastChoiceHouse"));

    rootNode = new ActiveSelector(auxroot, 2);
}

void IA::veryUnhappyBehaviour() {
    std::vector<Behaviour*> auxroot;

    //Defend
    std::vector<Behaviour*> auxdef;
    auxdef.push_back(new CRetreat(new ARetreat()));
    auxdef.push_back(new CDeployTroops(new ADeployTroops()));
    std::vector<Behaviour*> aux1;
    aux1.push_back(new CBuild(new ABuild(), "Barrack", buildings->getBuildingData("Barrack").metalCost, buildings->getBuildingData("Barrack").crystalCost, "DefenseBarrack"));
    aux1.push_back(new CRecruit(new ARecruit(), "StandardM", units->getUnitData("StandardM").metalCost, units->getUnitData("StandardM").crystalCost, "DefenseStandardM"));
    auxdef.push_back(new Selector(aux1));
    auxroot.push_back(new Selector(auxdef));

    //Attack
    std::vector<Behaviour*> auxat;
    auxat.push_back(new CAttack(new AAttack()));
    auxroot.push_back(new Selector(auxat));

    //City
    std::vector<Behaviour*> auxcity;
    //Army
    std::vector<Behaviour*> auxarmy;
    //Units
    std::vector<Behaviour*> auxunits;
    //Melees
    std::vector<Behaviour*> auxmel;
    auxmel.push_back(new CRecruit(new ARecruit(), "Idol", units->getUnitData("Idol").metalCost, units->getUnitData("Idol").crystalCost));
    auxmel.push_back(new CRecruit(new ARecruit(), "AdvancedM", units->getUnitData("AdvancedM").metalCost, units->getUnitData("AdvancedM").crystalCost));
    auxmel.push_back(new CRecruit(new ARecruit(), "StandardM", units->getUnitData("StandardM").metalCost, units->getUnitData("StandardM").crystalCost));
    auxunits.push_back(new Selector(auxmel));
    //Ranged
    std::vector<Behaviour*> auxran;
    auxran.push_back(new CRecruit(new ARecruit(), "AdvancedR", units->getUnitData("AdvancedR").metalCost, units->getUnitData("AdvancedR").crystalCost));
    auxran.push_back(new CRecruit(new ARecruit(), "StandardR", units->getUnitData("StandardR").metalCost, units->getUnitData("StandardR").crystalCost));
    auxunits.push_back(new Selector(auxran));
    //Siege
    std::vector<Behaviour*> auxsie;
    auxsie.push_back(new CRecruit(new ARecruit(), "Desintegrator", units->getUnitData("Desintegrator").metalCost, units->getUnitData("Desintegrator").crystalCost));
    auxsie.push_back(new CRecruit(new ARecruit(), "Launcher", units->getUnitData("Launcher").metalCost, units->getUnitData("Launcher").crystalCost));
    auxunits.push_back(new Selector(auxsie));
    auxarmy.push_back(new Selector(auxunits));
    //Buildings
    std::vector<Behaviour*> auxbuil;
    auxbuil.push_back(new CBuild(new ABuild(), "Barrack", buildings->getBuildingData("Barrack").metalCost, buildings->getBuildingData("Barrack").crystalCost));
    auxbuil.push_back(new CBuild(new ABuild(), "Barn", buildings->getBuildingData("Barn").metalCost, buildings->getBuildingData("Barn").crystalCost));
    auxbuil.push_back(new CBuild(new ABuild(), "Workshop", buildings->getBuildingData("Workshop").metalCost, buildings->getBuildingData("Workshop").crystalCost));
    auxarmy.push_back(new Selector(auxbuil));
    auxcity.push_back(new Selector(auxarmy));
    //Houses
    auxcity.push_back(new CBuild(new ABuild(), "House", buildings->getBuildingData("House").metalCost, buildings->getBuildingData("House").crystalCost));
    //Resources
    std::vector<Behaviour*> auxres;
    auxres.push_back(new CBuild(new ABuild(), "Quarry", buildings->getBuildingData("Quarry").metalCost, buildings->getBuildingData("Quarry").crystalCost));
    auxres.push_back(new CBuild(new ABuild(), "Siderurgy", buildings->getBuildingData("Siderurgy").metalCost, buildings->getBuildingData("Siderurgy").crystalCost));
    auxcity.push_back(new Selector(auxres));
    //Services
    std::vector<Behaviour*> auxser;
    auxser.push_back(new CBuild(new ABuild(), "Hospital", buildings->getBuildingData("Hospital").metalCost, buildings->getBuildingData("Hospital").crystalCost));
    auxser.push_back(new CBuild(new ABuild(), "Market", buildings->getBuildingData("Market").metalCost, buildings->getBuildingData("Market").crystalCost));
    auxser.push_back(new CBuild(new ABuild(), "School", buildings->getBuildingData("School").metalCost, buildings->getBuildingData("School").crystalCost));
    auxcity.push_back(new Selector(auxser));
    auxroot.push_back(new Selector(auxcity));

    //Last choice
    auxroot.push_back(new CBuild(new ABuild(), "House", buildings->getBuildingData("House").metalCost, buildings->getBuildingData("House").crystalCost, "LastChoiceHouse"));

    rootNode = new ActiveSelector(auxroot, 2);
}

std::string IA::getNextChoice() {
    return choices -> at(choiceIndex);
}

void IA::setChoiceIndex(i32 newIndex) {
    choiceIndex = newIndex;
}

std::string IA::getChosenBehaviour() {
    return chosenBehaviour;
}

ActiveSelector* IA::getRootNode() {
    return rootNode;
}

bool IA::getFast() {
    return fast;
}

i32 IA::getCityLevel() {
    return cityLevel + cityLevelInComing;
}

i32 IA::getHappiness() {
    return happiness + happinessInComing;
}

i32 IA::getMaxPeople() {
    return maxPeople + maxPeopleInComing;
}

i32 IA::getArmyLevel() {
    return armyLevel + armyLevelInComing;
}

void IA::modifyCityLevelInComing(i32 c) {
    cityLevelInComing = cityLevelInComing + c;
}

void IA::modifyHappinessInComing(i32 h) {
    happinessInComing = happinessInComing + h;
}

void IA::modifyArmyLevelInComing(i32 a) {
    armyLevelInComing = armyLevelInComing + a;
}

void IA::modifyMaxPeopleInComing(i32 m) {
    maxPeopleInComing = maxPeopleInComing + m;
}

// Down here so it doesn't clutter the constructor
void IA::initializeChoices() {
    choices = new std::vector<std::string>();
    choices -> push_back("Deploying troops");
    choices -> push_back("Train melee footman");
    choices -> push_back("Build barrack");
    choices -> push_back("Attacking");
    choices -> push_back("Retracting troops");
    choices -> push_back("Build school");
    choices -> push_back("Build market");
    choices -> push_back("Build hospital");
    choices -> push_back("Build siderurgy");
    choices -> push_back("Build quarry");
    choices -> push_back("Build home");
    choices -> push_back("Train mounted melee");
    choices -> push_back("Train creature");
    choices -> push_back("Train ranged footman");
    choices -> push_back("Train mounted ranged");
    choices -> push_back("Train catapult");
    choices -> push_back("Train ram");
    choices -> push_back("Build barn");
    choices -> push_back("Build workshop");
    choices -> push_back("Build tower");
    choices -> push_back("Build wall");
}
