#ifndef CSPEND_H
#define CSPEND_H

#include "Condition.h"

/**
 * @class CSpend
 * @brief Condition of the actions that cost resources. If it is needed but it can not be paid yet, it
 * becomes the priority of the AI, that saves for it until it is paid or it is not needed anymore.
 *
 */
class CSpend : public Condition {

    public:
        /**
         * @brief Constructor
         *
         * @param action to do when it is needed and it can be paid.
         * @param type building or unit, as in the JSON.
         * @param metal cost in metal.
         * @param crystal cost in crystal.
         * @param name of the decision, if it is not the type: the same building can be needed for several reasons.
         */
        CSpend(Action*, std::string type, i32 metal, i32 crystal, std::string name);

        /**
         * @brief Destructor.
         *
         */
        virtual ~CSpend();

        /**
         * @brief If it is needed, do it or save for it.
         *
         * @return Enumeration::BehaviourState Failure if it is not needed or it could not be done, so that
         * something else is tried.
         */
        Enumeration::BehaviourState Update();

        /**
         * @brief Get the name of the decision.
         *
         * @return const std::string&
         */
        const std::string &getName() const;

    protected:
        /**
         * @brief Whether the AI wants it now, even if it can not pay it.
         *
         */
        virtual bool isNeeded() = 0;

        /**
         * @brief Citizens that it costs.
         *
         */
        virtual i32 getCitizensCost();

        /**
         * @brief Choice that the debugger shows.
         *
         */
        virtual Enumeration::IAChoices getChoice() = 0;

        std::string type;
        std::string name;

    private:
        /**
         * @brief Whether waiting is useless, because nothing produces what is missing. It asks for it.
         *
         */
        bool askForMissing();

        i32 metal;
        i32 crystal;
};

#endif
