#include "Unit.h"

#include "Human.h"
#include "IA.h"
#include "Map.h"
#include "Hud.h"
#include "GraphicEngine/Window.h"
#include <WorldEngine/WorldGeometry.h>
#include <algorithm>
#include <functional>
#include <cmath>
#include "UnitFighter.h"
#include "Game.h"
#include "Sensor.h"
#include "IOEngine/IO.h"
#include "UnitManager.h"
#include <SoundEngine/SoundSystem.h>

//ToDo: revisar y limpiar esta clase

// Flag of the selected troop: seconds that it takes to go up, how much it does and its size.
// The height is the one of the models
// Distance between the places where two troops stop, and the one that makes one of them move away
static const f32 TROOP_GAP = 120, TROOP_NEAR = 95;

// Distance between two flags, that is a bit more than the width of their health bars, and how much more the
// selected one needs. And which part of their distance they come back each second when there is room
static const f32 FLAG_GAP = 90, FLAG_SELECTED_GAP = 35, FLAG_RETURN = 6;
static const f32 FLAG_TIME = 0.3f, FLAG_LIFT = 45, FLAG_SCALE = 1.9f, FLAG_HEIGHT = 98;

Unit::Unit(SceneNode* _layer, 
    i32 _id, 
    Enumeration::Team _team, 
    UnitData baseData,
    UnitManager* _unitManager) :Entity(_layer,
                                        _id,
                                        _team,
                                        Enumeration::EntityType::Unit,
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
                                        baseData.flagModel,
                                        baseData.bbOffset
                                    ),
                                    state(Enumeration::UnitState::Recruiting),
                                    type(baseData.type),
                                    building(baseData.buildingType),
                                    moveSpeed(baseData.moveSpeed),
                                    attackSpeed(baseData.attackSpeed),
                                    attackDamage(baseData.attackDamage),
                                    canAttack(true),
                                    armyLevel(baseData.armyLevel),
                                    pathManager(nullptr),
                                    pathFollow(),
                                    vectorDes(0,0),
                                    vectorSpd(0,0),
                                    readyToEnter(false),
                                    flagRaised(0),
                                    selectedFlagColor(baseData.selectedFlagColor),
                                    fighterRadius(baseData.troops >= 6 ? 16 : baseData.troops > 1 ? 24 : 40),
                                    wayClosed(false),
                                    attackEvent(baseData.attackEvent),
                                    moveEvent(baseData.moveEvent),
                                    selectEvent(baseData.selectEvent),
                                    unitFighters(baseData.troops, nullptr),
                                    maxPositionDesviation(baseData.moveSpeed * 0.5f),
                                    unitFighterHP(baseData.maxHP / baseData.troops),
                                    unitSensor(nullptr),
                                    unitManager(_unitManager)      
{
    unitSensor = new Sensor(this);

    recruitingTimer = new Timer(baseData.recruitingTime, false);
    recruitingTimer -> setCallback([&]() {
        if (recruitedCallback) recruitedCallback(this);
        switchState(Enumeration::UnitState::InHome);
        if(team == Enumeration::Team::Human){
            SoundSystem::Instance() -> stopVoiceEvent();
            SoundSystem::Instance() -> playVoiceEvent("endTroop");
        }
    });

    enemySensorTimer = new Timer(0.5, true, false);
    enemySensorTimer -> setCallback([&]() {
        if (state != Enumeration::UnitState::InHome && state != Enumeration::UnitState::Recruiting) {
            unitSensor->update();
            makeRoom();
        }
    });
    attackTimer = new Timer(attackSpeed, false, false);
    attackTimer -> setCallback([&]() {
        canAttack = true;
    });

    chaseTimer = new Timer(0.5, true, false);
    chaseTimer -> setCallback([&]() {
        if (target != nullptr) {
            wayClosed = !setPathToTarget(target -> getPosition());
        }
    });

    pathManager = new PathManager(this);

    for(std::size_t i = 0; i < unitFighters.size(); i++){
        unitFighters[i] = new UnitFighter(_layer, this, baseData.troopModel, baseData.moveSpeed, baseData.attackRange, i);
    }
}

Unit::~Unit() {
    WorldGeometry::Instance()->clearUnitCell(getPosition(), this);
    for (std::size_t i = 0; i < unitFighters.size(); i++) {
        unitManager->adjustUnitFighter(-1);
        delete unitFighters[i];
    }
    unitFighters.clear();
    delete unitSensor;
    delete pathManager;

    delete recruitingTimer;
    delete enemySensorTimer;
    delete attackTimer;
    delete chaseTimer;
}

void Unit::preTaxPlayer() {
    if (getTeam() == Enumeration::Team::Human) {
        Human::Instance() -> spendResources(getMetalCost(), getCrystalCost());
        Human::Instance() -> modifyHappiness(getHappinessVariation());
        Human::Instance() -> modifyCitizens(-getCitizensVariation());
        Human::Instance() -> modifyArmyLevel(armyLevel);
    } else {
        IA::Instance() -> spendResources(getMetalCost(), getCrystalCost());
        IA::Instance() -> modifyHappiness(getHappinessVariation());
        IA::Instance() -> modifyCitizens(-getCitizensVariation());
        IA::Instance() -> modifyArmyLevel(armyLevel);
    }
}

void Unit::updateFlag() {
    const f32 goal = unitManager -> getSelectedTroop() == this ? 1 : 0;
    if (flagRaised == goal) return;

    const f32 step = Window::Instance() -> getDeltaTime() / FLAG_TIME;
    flagRaised = goal > flagRaised ? std::min(goal, flagRaised + step) : std::max(goal, flagRaised - step);

    // It goes a bit too far before it stops. With 0 and 1 it is exactly 0 and 1
    const f32 left = flagRaised - 1;
    const f32 raised = 1 + 2.7f * left * left * left + 1.7f * left * left;
    const f32 scale = 1 + (FLAG_SCALE - 1) * raised;
    model -> setScale(Vector3<f32>(scale, scale, scale));
    modelLift = FLAG_LIFT * raised;
    // Over the flag
    barLift = modelLift + FLAG_HEIGHT * (scale - 1);
    setPosition(vectorPos);

    baseColor = Color(1 + (selectedFlagColor.r - 1) * flagRaised, 1 + (selectedFlagColor.g - 1) * flagRaised, 1 + (selectedFlagColor.b - 1) * flagRaised, 1);
    // If it is red because of an attack, it changes when it ends
    if (!tookDamageTimer -> isRunning()) setBaseColor();
}

void Unit::separateFlags(const std::vector<Unit*> &units, Vector3<f32> view) {
    const f32 flat = std::hypot(view.x, view.z);
    if (units.empty() || flat <= 0) return;
    const Vector2<f32> front(view.x / flat, view.z / flat), side(front.y, -front.x);
    // What is further is seen higher, but the lower the camera is, the less it is. With a limit, or they would go too far
    const f32 depth = std::max(0.6f, std::abs(view.y) / std::hypot(flat, view.y));

    // As the camera sees them. They start where they were, so they do not jump from one side to the other
    auto toView = [&](Vector2<f32> place) {
        return Vector2<f32>(place.x * side.x + place.y * side.y, (place.x * front.x + place.y * front.y) * depth);
    };
    auto getGap = [&](std::size_t i, std::size_t j) {
        return FLAG_GAP + FLAG_SELECTED_GAP * std::max(units[i] -> flagRaised, units[j] -> flagRaised);
    };
    std::vector< Vector2<f32> > flags;
    for (Unit *unit : units) flags.push_back(toView(unit -> vectorPos + unit -> modelOffset));

    // Each pair is moved away, and it can get near to others: a few times are enough, because it goes on in the next frame
    bool moved = true;
    for (i32 times = 0; times < 8 && moved; times++) {
        moved = false;
        for (std::size_t i = 0; i < units.size(); i++) for (std::size_t j = i + 1; j < units.size(); j++) {
            const f32 gap = getGap(i, j);
            Vector2<f32> way = flags[j] - flags[i];
            f32 distance = std::hypot(way.x, way.y);
            if (distance >= gap - 0.5f) continue;
            if (distance < 0.01f) {
                // In the same place: each pair towards a different side
                way = Vector2<f32>(std::cos(2.4f * (i + j)), std::sin(2.4f * (i + j)));
                distance = 0;
            } else way = way / distance;
            const Vector2<f32> push = way * ((gap - distance) / 2);
            flags[i] -= push;
            flags[j] += push;
            moved = true;
        }
    }

    // They go back to their troops only if there is room, or they would be pushing each other all the time
    const f32 back = std::min(1.0f, FLAG_RETURN * Window::Instance() -> getDeltaTime());
    for (std::size_t i = 0; i < units.size(); i++) {
        const Vector2<f32> nearer = flags[i] + (toView(units[i] -> vectorPos) - flags[i]) * back;
        bool room = true;
        for (std::size_t j = 0; j < units.size() && room; j++) {
            room = j == i || std::hypot(flags[j].x - nearer.x, flags[j].y - nearer.y) >= getGap(i, j);
        }
        if (room) flags[i] = nearer;
    }

    for (std::size_t i = 0; i < units.size(); i++) {
        const f32 along = flags[i].y / depth;
        const Vector2<f32> offset = Vector2<f32>(side.x * flags[i].x + front.x * along, side.y * flags[i].x + front.y * along) - units[i] -> vectorPos;
        const Vector2<f32> change = offset - units[i] -> modelOffset;
        if (std::hypot(change.x, change.y) < 0.01f) continue;
        units[i] -> modelOffset = offset;
        units[i] -> setPosition(units[i] -> vectorPos);
    }
}

void Unit::separateFighters(const std::vector<Unit*> &units) {
    for (std::size_t a = 0; a < units.size(); a++) for (std::size_t b = a; b < units.size(); b++) {
        Unit *first = units[a], *second = units[b];
        const Vector2<f32> between = second -> vectorPos - first -> vectorPos;
        // The soldiers can be a bit far from their troop, but not so much
        if (std::hypot(between.x, between.y) > 400) continue;

        f32 gap = first -> fighterRadius + second -> fighterRadius;
        // The enemies have to reach each other
        if (first -> team != second -> team) gap = std::min(gap, 0.8f * std::min(first -> attackRange, second -> attackRange));

        for (std::size_t i = 0; i < first -> unitFighters.size(); i++) {
            for (std::size_t j = a == b ? i + 1 : 0; j < second -> unitFighters.size(); j++) {
                UnitFighter *one = first -> unitFighters[i], *other = second -> unitFighters[j];
                Vector2<f32> way = other -> getVectorPosition() - one -> getVectorPosition();
                const f32 distance = std::hypot(way.x, way.y);
                if (distance >= gap - 0.5f) continue;
                // In the same place: each pair towards a different side
                const f32 angle = 2.4f * (i + 7 * j + a);
                way = distance < 0.01f ? Vector2<f32>(std::cos(angle), std::sin(angle)) : way / distance;
                const Vector2<f32> half = way * ((gap - distance) / 2);
                one -> push(half * -1);
                other -> push(half);
            }
        }
    }
}

void Unit::update() {
    updateFlag();
    updateUnitFighters();
    switch (state) {
        case Enumeration::UnitState::Recruiting:
            recruitingState();
        break;

        case Enumeration::UnitState::InHome:
            inHomeState();
        break;

        case Enumeration::UnitState::Idle:
            idleState();
        break;

        case Enumeration::UnitState::Move:
            moveState();
        break;

        case Enumeration::UnitState::AttackMove:
            attackMoveState();
        break;

        case Enumeration::UnitState::Attack:
            attackState();
        break;   

        case Enumeration::UnitState::Chase:
            chaseState();
        break;

        case Enumeration::UnitState::Retract:
            retractState();
        break;

        default: 
            //std::cout << "ERROR UNIT STATE \n";
        break;
    }
}

void Unit::switchState(Enumeration::UnitState newState) {
    switch (newState) {
        case Enumeration::UnitState::Recruiting:
            state = newState;
        break;

        case Enumeration::UnitState::InHome:
            chaseTimer->stop();
            enemySensorTimer->stop();
            switchUnitFigthersState(Enumeration::UnitFighterState::ufIdle);
            state = newState;
        break;

        case Enumeration::UnitState::Idle:
            chaseTimer->stop();
            enemySensorTimer->restart();
            state = newState;
        break;

        case Enumeration::UnitState::Move:
            changeTarget(nullptr);
            chaseTimer->stop();
            enemySensorTimer->stop();
            switchUnitFigthersState(Enumeration::UnitFighterState::ufMove);
            state = newState;
        break;

        case Enumeration::UnitState::AttackMove:
            changeTarget(nullptr);
            chaseTimer->stop();
            enemySensorTimer->restart();
            switchUnitFigthersState(Enumeration::UnitFighterState::ufMove);
            state = newState;
        break;

        case Enumeration::UnitState::Attack:
            chaseTimer->stop();
            enemySensorTimer->stop();
            switchUnitFigthersState(Enumeration::UnitFighterState::ufConfront);
            state = newState;
        break;   

        case Enumeration::UnitState::Chase:
            chaseTimer->restart();
            enemySensorTimer->stop();
            switchUnitFigthersState(Enumeration::UnitFighterState::ufMove);
            state = newState;
        break;

        case Enumeration::UnitState::Retract:
            changeTarget(nullptr);
            readyToEnter = false;
            chaseTimer -> stop();
            enemySensorTimer -> stop();
            switchUnitFigthersState(Enumeration::UnitFighterState::ufMove);
            state = newState;
        break;

        default: 
            //std::cout << "INVALID UNIT STATE \n";
        break;
    }
}

void Unit::recruitingState() {
    if (recruitingTimer -> isRunning()) {
        if (getTeam() == Enumeration::Team::Human) {
            Hud::Instance() -> modifyTroopFromQueue(getID(), recruitingTimer -> getElapsedTime() / recruitingTimer -> getMaxDuration());
        }
    }
}

/* Nothing? */
void Unit::inHomeState() {
    
}

void Unit::idleState() {
    if (target != nullptr) {
        switchState(Enumeration::UnitState::Attack);
    }
}

void Unit::moveState() {
    moveUnit();
}

/* ToDo: Tenemos que hablar si existen shortcuts para llamar este */
/* End this method */
void Unit::attackMoveState() {
    moveUnit();
}

void Unit::attackState() {
    if (target != nullptr) {
        if (inRangeOfAttack()) {
            if (canAttack) {
                target -> takeDamage(attackDamage);
                canAttack = false;
                attackTimer -> restart();
            }
        }
        else {
            switchState(Enumeration::UnitState::Chase);
            wayClosed = !setPathToTarget(target -> getPosition());
            moveUnit();
        }
    }
    else {
        switchState(Enumeration::UnitState::Idle);
    }
}

void Unit::chaseState() {
    if (target == nullptr) {
        switchState(Enumeration::UnitState::Idle);
    }
    else {
        if (inRangeOfAttack()) {
            switchState(Enumeration::UnitState::Attack);
        }
        else if (wayClosed && hasArrived() && pathFollow.empty()) {
            attackObstacle();
        }
        else {
            moveUnit();
        }
    }
}

void Unit::attackObstacle() {
    // Only once for each path that is searched
    wayClosed = false;

    Player *enemy = target -> getTeam() == Enumeration::Team::Human ? (Player*)Human::Instance() : (Player*)IA::Instance();
    Building *nearest = nullptr;
    f32 nearestDistance = viewRadius;
    for (const auto &building : *enemy -> getBuildingManager() -> getBuildings()) {
        // To its edge: the center of a wall can be further than the one of a house that is behind it
        const Box2D &box = building.second -> getHitbox();
        const f32 x = std::max({box.Left() - vectorPos.x, vectorPos.x - box.Right(), 0.0f});
        const f32 y = std::max({box.Top() - vectorPos.y, vectorPos.y - box.Bottom(), 0.0f});
        if (building.second == target || std::hypot(x, y) >= nearestDistance) continue;
        nearest = building.second;
        nearestDistance = std::hypot(x, y);
    }
    if (nearest != nullptr) setTarget(nearest);
}

void Unit::retractState() {
    if (readyToEnter) {
        // Nobody can see it or attack it inside of the hall
        putHostileTargetsToNull();
        WorldGeometry::Instance() -> clearUnitCell(getPosition(), this);
        setVisible(false);
        switchState(Enumeration::UnitState::InHome);
        triggerRetractedCallback();
    }
    else {
        moveUnit();
    }
}

void Unit::moveUnit() {
    if (hasArrived()) {
        if (pathFollow.empty()) {
            if (state == Enumeration::UnitState::Retract) {
                // It enters in the next update
                readyToEnter = true;
            }
            else if (state == Enumeration::UnitState::Chase) {
                // Out of range: chaseTimer looks for another path. It is not done here because,
                // without a way to the target, it would be done in each frame
            }
            else {
                switchState(Enumeration::UnitState::Idle);
            }
        } else {
            setUnitDestination(pathFollow.front());
            pathFollow.pop_front();
        }
    } else {
        calculateDirection();
        Vector2<f32> _oldPosition = vectorPos;
        vectorSpd = vectorDir * moveSpeed;
        vectorPos += vectorSpd;
        vectorPos = _oldPosition + (vectorPos - _oldPosition) * Window::Instance() -> getDeltaTimeVariance();
        // The last step ends in the destination. If it went past it, it could go back and forth forever
        if ((vectorPos - _oldPosition).dotProduct() > (vectorDes - _oldPosition).dotProduct()) vectorPos = vectorDes;
        WorldGeometry::Instance() -> updateUnitCell(_oldPosition, vectorPos, this);
        setPosition(vectorPos);
        unitSensor -> move(vectorPos);
    }
}

void Unit::triggerRecruitedCallback() {
    if (recruitedCallback) recruitedCallback(this);
}

void Unit::triggerRetractedCallback() {
    if (retractedCallback) retractedCallback(this);
}

void Unit::setUnitCell(Vector2<f32> vectorPosition) {
    WorldGeometry::Instance() -> setUnitCell(vectorPosition, this);
}

void Unit::skipRecruiting() {
    recruitingTimer -> stop();
}

void Unit::setUnitPosition(Vector2<f32> vectorData) {
    setPosition(vectorData);
    unitSensor -> move(vectorData);
    std::size_t size = unitFighters.size();

    for (std::size_t i = 0; i < size; i++) {
        unitFighters[i] -> setPosition(vectorData + WorldGeometry::Instance()->getSquadPosition(size - 1, i));
    }
}

void Unit::setUnitDestination(Vector2<f32> _vectorData) {
    if (state == Enumeration::UnitState::Move) {
        changeTarget(nullptr);
    }

    if (target == nullptr) {
        vectorFinalDestiny = vectorDes;
    }

    vectorDes = _vectorData;
    std::size_t size = unitFighters.size();

    for (std::size_t i = 0; i < size; i++) {
        unitFighters[i] -> setDestiny(_vectorData + WorldGeometry::Instance() -> getSquadPosition(size - 1, i));
    }
}

void Unit::setPath(const std::list< Vector2<f32> >& path) {
    pathFollow = path;
}

Vector2<f32> Unit::getRestPlace() const {
    if (state == Enumeration::UnitState::Idle || state == Enumeration::UnitState::Attack) return vectorPos;
    return pathFollow.empty() ? vectorDes : pathFollow.back();
}

Vector2<f32> Unit::findFreePlace(Vector2<f32> target) const {
    WorldGeometry *world = WorldGeometry::Instance();
    target = world -> clampToMap(target);
    // Next to a building, or on it, the path already looks for the nearest place
    if (world -> positionToCell(target) -> isBlocked()) return target;

    std::vector< Vector2<f32> > others;
    for (const auto &troop : *unitManager -> getInMapTroops()) {
        if (troop.second != this && troop.second -> state != Enumeration::UnitState::Retract) others.push_back(troop.second -> getRestPlace());
    }
    // In rings around it, from the nearest one
    for (i32 ring = 0; ring <= 5; ring++) {
        const i32 places = std::max(1, 6 * ring);
        for (i32 i = 0; i < places; i++) {
            const f32 angle = 2 * (f32)M_PI * i / places;
            Vector2<f32> place = target + Vector2<f32>(std::cos(angle), std::sin(angle)) * (TROOP_GAP * 1.05f * ring);
            if (place != world -> clampToMap(place) || world -> positionToCell(place) -> isBlocked()) continue;
            const bool free = std::none_of(others.begin(), others.end(), [&](const Vector2<f32> &other) {
                return std::hypot(other.x - place.x, other.y - place.y) < TROOP_GAP;
            });
            // Not at the other side of a wall
            if (free && (ring == 0 || !world -> checkLineCollision(target, place))) return place;
        }
    }
    return target;
}

void Unit::makeRoom() {
    if (state != Enumeration::UnitState::Idle || target != nullptr) return;
    for (const auto &troop : *unitManager -> getInMapTroops()) {
        // Only one of the two, and the other one stays
        const Unit *other = troop.second;
        if (other -> getID() >= getID() || other -> state != Enumeration::UnitState::Idle) continue;
        const Vector2<f32> gap = other -> vectorPos - vectorPos;
        if (std::hypot(gap.x, gap.y) >= TROOP_NEAR) continue;
        Vector2<f32> place = findFreePlace(vectorPos);
        if (place == vectorPos) return;
        // Looking for enemies while it goes
        switchState(Enumeration::UnitState::AttackMove);
        setPathToTarget(place);
        return;
    }
}

bool Unit::setPathToTarget(Vector2<f32> vectorData) {
    if (state == Enumeration::UnitState::Move || state == Enumeration::UnitState::AttackMove) vectorData = findFreePlace(vectorData);
    bool reachable = pathManager -> createPathTo(vectorData);
    if (!pathFollow.empty()) {
        setUnitDestination(pathFollow.front());
        pathFollow.pop_front();
    }
    return reachable;
}

void Unit::retract(Vector2<f32> hallPosition) {
    if (state == Enumeration::UnitState::Recruiting || state == Enumeration::UnitState::InHome
        || state == Enumeration::UnitState::Retract) return;

    switchState(Enumeration::UnitState::Retract);
    // If the way is closed, it gets as near as possible and stays outside
    if (!setPathToTarget(hallPosition)) switchState(Enumeration::UnitState::Move);
}

void Unit::setVisible(bool visible) {
    if (!visible) modelOffset = Vector2<f32>(0, 0);
    getModel() -> setActive(visible);
    bar -> setActive(visible);
    for (std::size_t i = 0; i < unitFighters.size(); i++) {
        unitFighters[i] -> setActive(visible);
    }
}

void Unit::setRecruitedCallback(std::function<void(Unit*)> f) {
    recruitedCallback = f;
}

void Unit::setRetractedCallback(std::function<void(Unit*)> f) {
    retractedCallback = f;
}

void Unit::takeDamage(i32 _damage) {
    i32 resistance(0);
    f32 percentage(0);

    if (team == Enumeration::Team::Human) {
        resistance = Human::Instance() -> getResistanceModifier();
    } else {
        resistance = IA::Instance() -> getResistanceModifier();
    }

    i32 dmg = _damage - resistance;

    // However happy its city is, each hit does some damage
    if (dmg < 1) {
        dmg = std::min(_damage, 1);
    }

    currentHP = currentHP - dmg;
    
    tookDamageTimer -> restart();
    setDamageColor();
    if (currentHP < 1) {
        // A copy, because they can remove themselves from the list
        std::vector<Entity*> attackers = hostile;
        for (std::size_t i = 0; i < attackers.size(); i++) {
            // The towers also attack, and they do not go anywhere
            if (attackers[i] -> getEntityType() != Enumeration::EntityType::Unit) continue;
            Unit* aux = (Unit*)attackers[i];
            aux -> setUnitDestination(aux -> getFinalDestination());
        }
        unitManager->deleteUnit(ID);
        return;
    } else {
        percentage = (float)currentHP / (float)maxHP;
		bar->setFrontWidth(percentage);
		bar->setFrontColor(Color(1.f-percentage, percentage, 0));
        i32 _qnty = std::floor(currentHP / unitFighterHP);
        if (currentHP % unitFighterHP != 0) {
            _qnty++;
        }
        while(_qnty < unitFighters.size()) {
            unitManager->adjustUnitFighter(-1);
            UnitFighter* tmp = unitFighters[unitFighters.size() - 1];
            unitFighters.erase(unitFighters.end() - 1);
            delete tmp;
        }
    }
}

void Unit::setTarget(Entity *newTarget) {
    changeTarget(newTarget);
    if (target != nullptr) {
        switchState(Enumeration::UnitState::Attack);
    }
    // Without enemies near, the unit keeps doing what it was doing
    else if (state == Enumeration::UnitState::Attack || state == Enumeration::UnitState::Chase) {
        switchState(Enumeration::UnitState::Idle);
    }
}

const string Unit::getAttackEvent() const{
    return attackEvent;
}

const string Unit::getMoveEvent() const{
    return moveEvent;
}

const string Unit::getSelectEvent() const{
    return selectEvent;
}

Vector2<f32> Unit::getDestination() const{
    return vectorDes;
}

Vector2<f32> Unit::getFinalDestination() const {
    return vectorFinalDestiny;
}

const std::list< Vector2<f32> >& Unit::getPath() const{
    return pathFollow;
}

const std::string Unit::getType() const{
    return type;
}

const std::string Unit::getBuildingName() const{
	return building;
}

Enumeration::UnitState Unit::getState() const{
    return state;
}

const i32 Unit::getArmyLevel() const{
    return armyLevel;
}

std::vector< Vector2<f32> > Unit::getInnerComponentsPosition() const{
    std::vector< Vector2<f32> > dummy;
    for(std::size_t i = 0; i < unitFighters.size(); ++i){
        dummy.push_back(unitFighters[i]->getVectorPosition());
    }
    return dummy;
}

const std::vector< UnitFighter* >& Unit::getUnitFighters() const{
    return unitFighters;
}

bool Unit::hasArrived() {
    if ((vectorPos - vectorDes).dotProduct() < maxPositionDesviation) {
        vectorSpd = Vector2<f32>(0, 0);
        return true;
    }
    return false;
}

void Unit::calculateDirection() {
    Vector2<f32> _incVector = vectorDes - vectorPos;
    /* Normalize */
    f32 distance = std::sqrt(std::pow(_incVector.x, 2) + std::pow(_incVector.y ,2));
    
    if (distance != 0) {
        vectorDir = _incVector / distance;        
    }   
    else {
        vectorDir = Vector2<f32>(0, 0);
    }
}

void Unit::updateUnitFighters() {
    updateFlockingSensor();
    for (std::size_t i = 0; i < unitFighters.size(); i++) {
        unitFighters[i] -> update();
    }
}

void Unit::updateFlockingSensor() {
    std::vector<Unit*> nearUnits = WorldGeometry::Instance() -> getNeighborUnits(vectorPos);
    std::vector<UnitFighter*> dummyFighters;
    std::vector<UnitFighter*> dummySpace;
    for (std::size_t i = 0; i < nearUnits.size(); i++) {
        dummySpace = nearUnits[i] -> getUnitFighters();
        dummyFighters.insert(dummyFighters.end(), dummySpace.begin(), dummySpace.end());
    }
    nearUnitFighters = dummyFighters;
    for (std::size_t i = 0; i < unitFighters.size(); i++) {
        unitFighters[i] -> setNearFighters(nearUnitFighters);
    }
}

void Unit::switchUnitFigthersState(Enumeration::UnitFighterState _state){
    for(std::size_t i = 0; i < unitFighters.size(); ++i){
        unitFighters[i]->switchState(_state);
    }
}