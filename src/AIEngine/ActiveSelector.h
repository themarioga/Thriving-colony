#ifndef ACTIVESELECTOR_H
#define ACTIVESELECTOR_H

#include "Selector.h"
#include "Behaviour.h"

/**
 * @class ActiveSelector.
 * @brief Create a ActiveSelector type object. Public heritage from Selector class.
 */
class ActiveSelector : public Selector {
    
    public:
        /**
         * @brief ActiveSelector constructor.
         * 
         * @param urgent is how many children, from the first one, do not wait for the priority.
         */
        ActiveSelector(std::vector<Behaviour*>, i32 urgent);

        /**
         * @brief ActiveSelector destructor.
         */
        virtual ~ActiveSelector();
        
        /**
         * @brief Update the urgent children, then the priority and then the rest, until one of them succeeds. The
         * priority is forgotten if it fails: it is not needed anymore, or it can not be done.
         * 
         * @return Enumeration::BehaviourState::Success when the Update has been done and Enumeration::BehaviourState::Failure in other case.
         * @see Update() method from Selector class.
         */
        Enumeration::BehaviourState Update();

        /**
         * @brief Set the priority to a new priority choice.
         * 
         * @param Behaviour is the new value for priority variable.
         */
        void setPriority(Behaviour*);

        /**
         * @brief Get the value of the priority choice.
         * 
         * @return Pointer to a Behaviour object that will be the value of priority variable.
         */
        Behaviour* getPriority();

    private:
        //Pointer to the priority choice of the IA. It can be nullptr.
        Behaviour* priority;

        //Children that are updated before the priority.
        i32 urgent;

};

#endif