#ifndef BEHAVIOUR_TREE_H
#define BEHAVIOUR_TREE_H

#include <Types.h>
#include <string>

class BehaviourTree {
    
    public:
        BehaviourTree();
        virtual ~BehaviourTree();
        bool needResourcesInvestment();

        bool readyToAttack();

        f32 calculateMetalProductionRate();
        f32 calculateCrystalProductionRate();
        f32 calculateCitizensRate();
        f32 calculateArmyCitizensRate();

        // The troops are recruited by groups, to keep the proportion between them
        enum UnitGroup { Melee, Ranged, Siege, NoGroup };

        static UnitGroup getGroup(const std::string &type);

        /**
         * @brief Whether the building of this unit is finished, and the city has the level that it needs.
         *
         */
        bool canTrain(const std::string &type);

        /**
         * @brief Get the group that is farthest from its proportion of the army, from the ones that can be trained.
         *
         * @return UnitGroup NoGroup if nothing can be trained.
         */
        UnitGroup getWantedGroup();

        /**
         * @brief Whether there is not any building of this type, neither finished nor being built.
         *
         */
        bool isMissing(const std::string &building);

        /**
         * @brief Get how many buildings of this type there are, with the ones that are being built.
         *
         */
        i32 countBuildings(const std::string &type);

        /**
         * @brief Whether the city should have one more tower: a few as it grows, and more once it has been attacked.
         *
         */
        bool needsTower();

        i32 getHospitalMilestone();
        i32 getMarketMilestone();
        i32 getQuarryMilestone();
        
        i32 getCreatureMilestone();
        i32 getMountedCreatureMilestone();

        i32 getHappinessThreshold();
        i32 getAttackThreshold();

        f32 getCitizensThreshold();

        bool getShortOnCrystal();
        bool getShortOnMetal(); 

        bool getNeedSoldiers();

        //Goal oriented
        void setRequireCrystal(bool);
        bool getRequireCrystal();

        void setRequireCitizens(bool);
        bool getRequireCitizens();

        void init(i32);

        i32 quarryMilestone;
        i32 mountedCreatureMilestone;
        i32 wallMilestone;
        i32 towerMilestone;
        i32 barnMilestone;
        i32 workshopMilestone;
        i32 creatureMilestone;
    protected:
        i32 happinessThreshold;
        i32 attackThreshold;

        i32 hospitalMilestone;
        i32 marketMilestone;

        f32 metalThreshold;
        f32 crystalThreshold;
        f32 citizensThreshold;
        f32 armyThreshold;
        f32 meleeThreshold;
        f32 rangeThreshold;
        f32 siegeThreshold;

        // The production rate of a given resource is low in comparison with your city level
        bool shortOnMetal;
        bool shortOnCrystal;

        bool needSoldiers;
        bool requireCrystal;

        bool requireCitizens;

    private:
};

#endif