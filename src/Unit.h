#ifndef UNIT_H
#define UNIT_H


#include <string>
#include <list>
#include <Types.h>
#include <Entity.h>
#include <PathPlanner/PathManager.h>
#include <EntityData.h>
#include <Enumeration.h>

class UnitManager;
class Sensor;
class UnitFighter;
/**
 * @class Unit.
 * @brief Create a Unit type object. Public heritage from Entity class.
 */
class Unit : public Entity {
    
    public:
        Unit(SceneNode* _layer, i32 _id, Enumeration::Team _team, UnitData baseData, UnitManager* _unitManager);
        /* Initialize functions */
        virtual ~Unit();
        virtual void preTaxPlayer();
        /* Do something functions */
        void update();
        void switchState(Enumeration::UnitState);
        void switchUnitFigthersState(Enumeration::UnitFighterState _ufState);
        void triggerRecruitedCallback();
        void triggerRetractedCallback();
        void setUnitCell(Vector2<f32>);
        void setUnitPosition(Vector2<f32>);
        // For the troops that do not come out of a building
        void skipRecruiting();
        void setUnitDestination(Vector2<f32>);
        void setPath(const std::list< Vector2<f32> >&);
        // False if the unit can not get there: it goes as near as possible
        bool setPathToTarget(Vector2<f32>);
        // Goes back to the hall and enters
        void retract(Vector2<f32> hallPosition);
        // Shows or hides the flag, the soldiers and the health bar
        void setVisible(bool);
        void setRecruitedCallback(std::function<void(Unit*)>);
        void setRetractedCallback(std::function<void(Unit*)>);
        void takeDamage(i32 _damage);
        void setTarget(Entity *newTarget);
        /* Getters */
        Vector2<f32> getDestination() const;
        Vector2<f32> getFinalDestination() const;
        const std::list< Vector2<f32> >& getPath() const;
        const std::string getType() const;
        const std::string getBuildingName() const;
        Enumeration::UnitState getState() const;
        const i32 getArmyLevel() const;
        std::vector< Vector2<f32> > getInnerComponentsPosition() const;
        const std::vector< UnitFighter* >& getUnitFighters() const;

        const std::string getAttackEvent() const;
        const std::string getMoveEvent() const;
        const std::string getSelectEvent() const;
        
    private:
        void recruitingState();
        void inHomeState();
        void idleState();
        void moveState();
        void attackMoveState();
        void attackState();
        void chaseState();

        /**
         * @brief Attack the nearest building of the enemy, like a wall, because it does not let the unit reach its target.
         */
        void attackObstacle();
        void retractState();
        void moveUnit();
        // The flag of the selected troop goes up, and it is bigger and brighter
        void updateFlag();
        
        
        bool hasArrived();
        void calculateDirection();
        void updateUnitFighters();
        void updateFlockingSensor();
        
        Enumeration::UnitState state;
        
        const std::string type;

		//Recruit building name
		const std::string building;

        //Speed with which the unit moves.
        const i32 moveSpeed;
        const i32 attackSpeed;
        const i32 attackDamage;
        bool canAttack;
        const i32 armyLevel;

        Timer* recruitingTimer;
        Timer* enemySensorTimer;
        Timer* attackTimer;
        Timer* chaseTimer;

        PathManager* pathManager;
        std::list< Vector2<f32> > pathFollow;
        std::function<void(Unit*)> recruitedCallback;
        std::function<void(Unit*)> retractedCallback;
        Vector2<f32> vectorDes;
        Vector2<f32> vectorSpd;
        Vector2<f32> vectorDir;
        Vector2<f32> vectorFinalDestiny;
        bool readyToEnter;
        // How much the flag is raised, from 0 to 1
        f32 flagRaised;
        const Color selectedFlagColor;
        //True if there is not any way to the target that the unit is chasing.
        bool wayClosed;
        const std::string attackEvent;
        const std::string moveEvent;
        const std::string selectEvent;
        std::vector< UnitFighter* > unitFighters;
        std::vector< UnitFighter* > nearUnitFighters;
        const f32 maxPositionDesviation;
        const i32 unitFighterHP;
        Sensor* unitSensor;
        UnitManager* unitManager;
};

#endif