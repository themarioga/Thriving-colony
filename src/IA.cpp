#include "IA.h"
#include "Game.h"
#include <WorldEngine/WorldGeometry.h>
#include <PathPlanner/AStar.h>
#include <algorithm>
#include <iostream>
#include <random>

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

// From the command center to its towers: out of the houses, and near enough for the troops that defend it
static const f32 TOWER_DISTANCE = 700;
// Between one tower and the next one. Their ranges overlap, and the troops can go between them
static const f32 TOWER_SPACING = 320;

// The names are the ones of IA.behaviours, in the maps
const std::map<Enumeration::IABehaviour, IA::Personality> IA::PERSONALITIES = {
    {Enumeration::IABehaviour::VeryHappy, {"VeryHappy", {Services, Resources, Houses, Army}}},
    {Enumeration::IABehaviour::Happy, {"Happy", {Houses, Services, Resources, Army}}},
    {Enumeration::IABehaviour::Neutral, {"Neutral", {Resources, Houses, Services, Army}}},
    {Enumeration::IABehaviour::Unhappy, {"Unhappy", {Resources, Army, Houses, Services}}},
    {Enumeration::IABehaviour::VeryUnhappy, {"VeryUnhappy", {Army, Houses, Resources, Services}}}
};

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
    delete updateTimer;
}

void IA::Init(std::string _race, const std::vector<std::string> &behaviours, bool passive) {
    Player::Init();

    happinessInComing = 0;
    cityLevelInComing = 0;
    armyLevelInComing = 0;
	maxPeopleInComing = 0;
    everAttacked = false;

    buildings = new BuildingManager(Enumeration::Team::IA, _race);
    units = new UnitManager(Enumeration::Team::IA, _race);

    tree = new BehaviourTree();
    rootNode = nullptr;
    setBehaviour(chooseBehaviour(behaviours));

    // Choices for the debugging system
    choiceIndex = 0;
    initializeChoices();

    // A passive one never decides anything: its troops only do what somebody else orders
    updateTimer = new Timer(UPDATE_SECONDS, true, !passive);
    updateTimer -> setCallback([&]() {
        rootNode -> Update();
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
    delete updateTimer;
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

bool IA::determinatePositionTower(const Box2D& towerHitbox, Vector2<f32>& position) const {
    WorldGeometry *world = WorldGeometry::Instance();
    const Vector2<f32> hall = hallPosition.toVector2(), enemy = Human::Instance() -> hallPosition.toVector2();

    // The straight line could go through a mountain. The cells of the halls are blocked by themselves
    Cell *from = world -> getValidCell(hall, enemy, towerHitbox), *to = world -> getValidCell(enemy, hall, towerHitbox);
    if (from == nullptr || to == nullptr) return false;
    AStar search(from, to);
    search.Search();
    Vector2<f32> front = enemy;
    for (const Vector2<f32> &point : search.getPath()) {
        front = point;
        if (getDistanceToHall(point) >= TOWER_DISTANCE) break;
    }
    const f32 distance = getDistanceToHall(front);
    if (distance == 0) return false;
    const Vector2<f32> side(-(front.y - hall.y) / distance, (front.x - hall.x) / distance);

    // In the middle, and then one to each side. The place of a destroyed one is used again
    std::map<i32, Building*> *all = buildings -> getBuildings();
    for (i32 i = 0; ; i++) {
        const Vector2<f32> place = front + side * (TOWER_SPACING * ((i + 1) / 2) * (i % 2 ? 1 : -1));
        const bool used = std::any_of(all -> begin(), all -> end(), [&](const auto &building) {
            const Vector2<f32> gap = building.second -> getPosition() - place;
            return building.second -> getType() == "Tower" && std::hypot(gap.x, gap.y) < TOWER_SPACING / 2;
        });
        if (used) continue;

        Cell *cell = world -> getValidCell(place, hall, towerHitbox, true);
        if (cell == nullptr) return false;
        position = world -> correctBuildingPosition(cell -> getPosition(), towerHitbox);
        return true;
    }
}

bool IA::getEverAttacked() const {
    return everAttacked;
}

bool IA::getUnderAttack() {
    underAttack = getAttacker() != nullptr;
    if (underAttack) everAttacked = true;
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

Enumeration::IABehaviour IA::chooseBehaviour(const std::vector<std::string> &names) {
    std::vector<Enumeration::IABehaviour> pool, all;
    for (const auto &[option, personality] : PERSONALITIES) {
        all.push_back(option);
        if (std::find(names.begin(), names.end(), personality.name) != names.end()) pool.push_back(option);
    }
    for (const std::string &name : names) {
        if (std::none_of(PERSONALITIES.begin(), PERSONALITIES.end(), [&](const auto &p) { return p.second.name == name; })) {
            std::cerr << "Unknown AI behaviour: " << name << std::endl;
        }
    }
    if (pool.empty()) pool = all;

    std::random_device random;
    return pool[std::uniform_int_distribution<std::size_t>(0, pool.size() - 1)(random)];
}

void IA::setBehaviour(Enumeration::IABehaviour newBehaviour) {
    behaviour = newBehaviour;
    tree -> init(behaviour);
    delete rootNode;
    rootNode = createRootNode(PERSONALITIES.at(behaviour).city);
}

ActiveSelector* IA::createRootNode(const std::vector<CityNeed> &cityOrder) {
    auto build = [&](const std::string &type, const std::string &name = "") -> Behaviour* {
        const BuildingData &data = buildings -> getBuildingData(type);
        return new CBuild(new ABuild(), type, data.metalCost, data.crystalCost, name);
    };
    auto recruit = [&](const std::string &type, const std::string &name = "") -> Behaviour* {
        const UnitData &data = units -> getUnitData(type);
        return new CRecruit(new ARecruit(), type, data.metalCost, data.crystalCost, name);
    };
    auto select = [](std::vector<Behaviour*> children) -> Behaviour* { return new Selector(children); };

    Behaviour *defense = select({
        new CRetreat(new ARetreat()),
        new CDeployTroops(new ADeployTroops()),
        build("Barrack", "DefenseBarrack"),
        recruit("StandardM", "DefenseStandardM")
    });

    std::vector<Behaviour*> city;
    for (CityNeed need : cityOrder) {
        switch (need) {
            case Services:
                city.push_back(select({build("Hospital"), build("Market"), build("School")}));
            break;
            case Resources:
                city.push_back(select({build("Quarry"), build("Siderurgy")}));
            break;
            case Houses:
                city.push_back(build("House"));
            break;
            case Army:
                // In each group, the most advanced ones first
                city.push_back(select({
                    select({recruit("Idol"), recruit("AdvancedM"), recruit("StandardM")}),
                    select({recruit("AdvancedR"), recruit("StandardR")}),
                    select({recruit("Desintegrator"), recruit("Launcher")}),
                    select({build("Barrack"), build("Barn"), build("Workshop"), build("Tower")})
                }));
            break;
        }
    }

    // The first two do not wait for the priority
    return new ActiveSelector({defense, new CAttack(new AAttack()), select(city), build("House", "LastChoiceHouse")}, 2);
}

std::string IA::getNextChoice() {
    return choices -> at(choiceIndex);
}

void IA::setChoiceIndex(i32 newIndex) {
    choiceIndex = newIndex;
}

const std::string& IA::getBehaviourName() const {
    return PERSONALITIES.at(behaviour).name;
}

ActiveSelector* IA::getRootNode() {
    return rootNode;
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
