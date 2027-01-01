#ifndef BUILDING_H
#define BUILDING_H

#include "Entity.h"
#include <functional>
#include <EntityData.h>
#include <Types.h>
#include <IOEngine/Timer.h>
#include "OBDEngine/OBDBillboard.h"

#include <irrlicht/irrlicht.h>
/**
 * @class Building.
 * @brief Create a Building type object. Public heritage from Entity class.
 */
class BuildingManager;
class Projectile;
class Building : public Entity {
    public:
        /**
         * @brief Buiding constructor.
         * 
         * @param SceneNode is the layer where the building will be created.
         * @param id32 is the id number that will identify the building.
         * @param Enumeration::Team is the team to which belongs the building: Enumeration::Team::Human or Enumeration::Team::IA.
         * @param BuildingData is the data of the building.
         */
        Building(SceneNode*, i32, Enumeration::Team, BuildingData, BuildingManager* _buildingManager);

        /**
         * @brief Building destructor.
         */
        virtual ~Building();
		
        /**
         * @brief Start the building process
         */
        void startBuilding();

        /**
         * @brief Attack the enemy troops in range, if the building is finished and can attack. It has to be called in each frame.
         */
        void update();

		/**
		 * @brief 
		 * 
		 * @param _damage 
		 */
        void takeDamage(i32 _damage);

        /**
         * @brief Set the callback variable as the function passed by parameter.
         * 
         * @param std::function is the function to set as the callback variable of the building and have to be void and get a Building pointer as parameter.
         */
        void setFinishedCallback(std::function<void(Building*)>);

        /**
         * @brief Take away from the player what a finished building gave to the city, before deleting it.
         */
        void revertCityStats();

        /**
         * @brief Turn the building 90 degrees: the model, and also the cells that it takes up.
         */
        void rotate();

        /**
         * @brief End the construction in the next frame.
         */
        void finishNow();

        /**
         * @brief Set the Cant Build Mat object
         */
        void setCantBuildColor();

		/**
		 * @brief Set the Building Color object
		 * 
		 */
		void setBuildingColor();

		/**
		 * @brief Set the Target object
		 * 
		 * @param newTarget 
		 */
        void setTarget(Entity *newTarget);

        /**
         * @brief Get the finished variable of the building.
         * 
         * @return Value finished variable (true if the building is finished or false if it is not).
         */
        bool getFinished();

        /**
         * @brief Get the type variable of the building.
         * 
         * @return std::string that will be the value of the type variable.
         */
        std::string getType();

		/**
		 * @brief Get the Building Time object
		 * 
		 * @return i32 
		 */
		i32 getBuildingTime();

        std::vector< Vector2<f32> > getInnerComponentsPosition() const;

        /**
         * @brief Check if it attacks the enemy troops.
         */
        bool getArmed() const;

        /**
         * @brief Get the range that is shown to the player, from the center of the building.
         * 
         * @return f32 how far its player can build in the command center, how far it attacks in the armed ones, and 0 in the rest.
         */
        f32 getRange() const;

    private:
        /**
         * @brief Fills the bar of the construction, and keeps it above the one of the life from any point of view.
         */
        void updateProgressBar();

        /**
         * @brief Subtract the metal and crystal cost of the building to the metal and crystal available of the player (Human or IA) and add the city level that provided by the building to the player's city level (Human or IA).
         */
        void taxPlayer();

        /**
         * @brief Add the happiness and citizens provided by the building to the player's happiness and citizens (Human or IA).
         */
        void adjustCityStats();

        /**
         * @brief Aim at the closest enemy troop, if there is any in range.
         */
        void searchTarget();

        /**
         * @brief Damage the target, that can die.
         */
        void shoot();

        //Amount of level that provides to the player's city.
        i32 cityLevel;

        //Type of the building
        std::string buildingType;

		//
		i32 buildingTime;

        //Building timer used for the construction time.
        Timer* buildTimer;

        //True once the building has been built.
        bool finished;

        //How much of the building is built. nullptr if it is not being built.
        Billboard* progressBar;

        //Finish the building.
        std::function<void(Building*)> callback;

		//
        BuildingManager* buildingManager;

        //Only the buildings with damage and range attack.
        bool isArmed;

        //Time between shots, and between searches while there is not any enemy in range. nullptr if the building is not armed.
        Timer* attackTimer;
        Timer* searchTimer;

        bool canAttack;
        bool canSearch;

        //What is seen when it shoots. nullptr if the building is not armed.
        Projectile* projectile;
};

#endif