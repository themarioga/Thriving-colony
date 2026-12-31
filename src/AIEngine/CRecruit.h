#ifndef CRECRUIT_H
#define CRECRUIT_H

#include "CSpend.h"

/**
 * @class CRecruit
 * @brief Decides whether the AI needs a unit. See CSpend.
 */
class CRecruit : public CSpend {

    public:
        /**
         * @brief Constructor.
         *
         * @see CSpend. Without a name, it is the type.
         */
        CRecruit(Action*, std::string type, i32 metal, i32 crystal, std::string name = "");

        /**
         * @brief Destructor.
         */
        virtual ~CRecruit();

    protected:
        bool isNeeded();
        i32 getCitizensCost();
        Enumeration::IAChoices getChoice();
};

#endif
