#ifndef ARETREAT_H
#define ARETREAT_H

#include "Action.h"

class Unit;

/**
 * @class ARetreat
 * @brief Crea un objeto tipo ARetreat
 */
class ARetreat : public Action {
    
    public:
        /**
         * @brief Constructor de ARetreat
         */
        ARetreat();
        /**
         * @brief Destructor de ARetreat
         */
        virtual ~ARetreat();

        Enumeration::BehaviourState Update();
        Enumeration::BehaviourState Update(std::string);

        /**
         * @brief Whether the troop is defending the city, and not in the one of the enemy or on the way.
         */
        static bool isNearHall(Unit*);

    private:
};

#endif