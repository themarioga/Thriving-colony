#include "Building.h"
#include "Game.h"

#include "Human.h"
#include "IA.h"
#include "GraphicEngine/Window.h"
#include "BuildingManager.h"
#include "Map.h"
#include "Projectile.h"
#include <WorldEngine/WorldGeometry.h>
#include <SoundEngine/SoundSystem.h>

// Height of the top of the towers, and of the middle of the troops
static const f32 SHOT_HEIGHT = 90.0f;
static const f32 TARGET_HEIGHT = 25.0f;

Building::Building(
	SceneNode *_layer,
	i32 _id, 
	Enumeration::Team _team, 
	BuildingData baseData,
	BuildingManager* _buildingManager) :
		Entity(
			_layer,
			_id,
			_team,
			Enumeration::EntityType::Building,
			baseData.maxHP,
			baseData.viewRadius,
			baseData.attackRange,
			baseData.attackDamage,
			baseData.attackSpeed,
			baseData.metalCost,
			baseData.crystalCost,
			baseData.happinessVariation,
			baseData.citizensVariation,
			baseData.cellsX,
			baseData.cellsY,
			baseData.modelPath,
			baseData.bbOffset
		), 
		cityLevel(baseData.cityLevel),
		buildingType(baseData.type),
		buildingTime(baseData.buildingTime),
		finished(false),
		callback(nullptr),
		buildingManager(_buildingManager),
		isArmed(baseData.attackDamage > 0 && baseData.attackRange > 0),
		attackTimer(nullptr),
		searchTimer(nullptr),
		canAttack(true),
		canSearch(true),
		projectile(nullptr)
{
    if (isArmed) {
        // They only set a flag: killing a troop deletes its timers, and it can not be done while they are being updated
        attackTimer = new Timer(baseData.attackSpeed, false, false);
        attackTimer -> setCallback([&]{ canAttack = true; });
        searchTimer = new Timer(0.5, false, false);
        searchTimer -> setCallback([&]{ canSearch = true; });
        projectile = new Projectile(_layer);
    }

    // Set the building timer
    buildTimer = new Timer(baseData.buildingTime, false, false);
    buildTimer -> setCallback([&]{
        finished = true;
        adjustCityStats();
		setBaseColor();
        if(team == Enumeration::Team::Human){
            SoundSystem::Instance() -> stopVoiceEvent();
            SoundSystem::Instance() -> playVoiceEvent("endBuilding");
        }
        if (callback != nullptr) callback(this);
    });
}

Building::~Building() {
    WorldGeometry::Instance() -> clearBuildingCell(this);
    delete buildTimer;
    buildTimer = nullptr;
    delete attackTimer;
    delete searchTimer;
    delete projectile;
}

void Building::startBuilding() {
    taxPlayer();
	model -> setColor(Color(0, 1, 0, 1));
    buildTimer -> start();
}

void Building::taxPlayer() {
    //Tax the player
    if (getTeam() == Enumeration::Team::Human) {
        Human::Instance() -> spendResources(getMetalCost(), getCrystalCost());
    } else {
        IA::Instance() -> spendResources(getMetalCost(), getCrystalCost());
        IA::Instance() -> modifyHappinessInComing(getHappinessVariation());
        IA::Instance() -> modifyMaxPeopleInComing(getCitizensVariation());   
        IA::Instance() -> modifyCityLevelInComing(cityLevel);
    }
}

void Building::adjustCityStats() {
    // Adjust the stats of the player
    if (getTeam() == Enumeration::Team::Human) {
        Human::Instance() -> modifyHappiness(getHappinessVariation());
        Human::Instance() -> modifyMaxPeople(getCitizensVariation());   
        Human::Instance() -> modifyCityLevel(cityLevel);
    } else {
        IA::Instance() -> modifyHappiness(getHappinessVariation());
        IA::Instance() -> modifyMaxPeople(getCitizensVariation());   
        IA::Instance() -> modifyCityLevel(cityLevel);
        IA::Instance() -> modifyHappinessInComing(- getHappinessVariation());
        IA::Instance() -> modifyMaxPeopleInComing(- getCitizensVariation());   
        IA::Instance() -> modifyCityLevelInComing(- cityLevel);
    }
}

void Building::revertCityStats() {
    if (!finished) {
        // The city does not have its advantages yet, but the AI was counting on them
        if (getTeam() == Enumeration::Team::IA) {
            IA::Instance() -> modifyHappinessInComing(- getHappinessVariation());
            IA::Instance() -> modifyMaxPeopleInComing(- getCitizensVariation());
            IA::Instance() -> modifyCityLevelInComing(- cityLevel);
        }
        return;
    }

    Player *player = Human::Instance();
    if (getTeam() == Enumeration::Team::IA) player = IA::Instance();

    player -> modifyHappiness(- getHappinessVariation());
    player -> modifyMaxPeople(- getCitizensVariation());
    player -> modifyCityLevel(- cityLevel);
}

void Building::setFinishedCallback(std::function<void(Building*)> f) {
    callback = f;
}

bool Building::getFinished() {
    return finished;
}

std::string Building::getType() {
    return buildingType;
}

//ToDo: revisar billboards
void Building::takeDamage(i32 _damage) {
    f32 percentage(0);
    currentHP = currentHP - _damage;
    
    if (currentHP < 1) {
        buildingManager->deleteBuilding(ID);
        return;
    }
    else {
        percentage = (float)currentHP / (float)maxHP;
		bar->setFrontWidth(percentage);
		bar->setFrontColor(Color(1.f-percentage, percentage, 0));
        tookDamageTimer -> restart();
        // Tint the model red
        setDamageColor();
    }
}

void Building::setTarget(Entity *newTarget) {
    changeTarget(newTarget);
    // When the target dies or hides, the next one does not have to wait
    if (target == nullptr) canSearch = true;
}

void Building::update() {
    if (!isArmed || !finished) return;

    projectile -> update();

    if (target != nullptr && !inRangeOfAttack()) setTarget(nullptr);
    if (target == nullptr && canSearch) searchTarget();

    if (target != nullptr && canAttack) shoot();
}

void Building::shoot() {
    canAttack = false;
    attackTimer -> restart();

    // From the top of the tower to the middle of the troop
    Terrain *terrain = Map::Instance() -> getTerrain();
    const Vector2<f32> to = target -> getPosition();
    projectile -> launch(
        Vector3<f32>(vectorPos.x, terrain -> getY(vectorPos.x, vectorPos.y) + SHOT_HEIGHT, vectorPos.y),
        Vector3<f32>(to.x, terrain -> getY(to.x, to.y) + TARGET_HEIGHT, to.y)
    );

    // The last thing, because the target can die
    target -> takeDamage(attackDamage);
}

void Building::searchTarget() {
    canSearch = false;
    searchTimer -> restart();

    // The range starts at the edge of both entities. The cells that the box touches are searched whole
    const f32 reach = attackRange + hitBox.getRadius() + cSize;
    Entity *closest = nullptr;
    WorldGeometry::Instance() -> getCollidingEntities(Box2D(vectorPos - reach, vectorPos + reach), &closest, team);
    // It is only a building if there are not any troops
    if (closest == nullptr || closest -> getEntityType() != Enumeration::EntityType::Unit) return;

    changeTarget(closest);
    if (!inRangeOfAttack()) changeTarget(nullptr);
}

void Building::setCantBuildColor() {
	model -> setColor(Color(0, 0, 1, 1));
}

i32 Building::getBuildingTime() {
	return buildingTime;
}

std::vector< Vector2<f32> > Building::getInnerComponentsPosition() const{
    std::vector< Vector2<f32> > dummy;
    dummy.push_back(vectorPos);
    return dummy;
}

bool Building::getArmed() const {
    return isArmed;
}

f32 Building::getRange() const {
    if (buildingType == "MainBuilding") {
        if (getTeam() == Enumeration::Team::Human) return Human::Instance() -> buildableRange;
        return IA::Instance() -> buildableRange;
    }
    // As in inRangeOfAttack: it starts at the edge of the building
    return isArmed ? attackRange + hitBox.getRadius() : 0;
}
