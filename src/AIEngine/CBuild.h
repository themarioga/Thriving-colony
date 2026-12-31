#ifndef CBUILD_H
#define CBUILD_H

#include "CSpend.h"

/**
 * @class CBuild
 * @brief Decides whether the AI needs a building. See CSpend.
 */
class CBuild : public CSpend {

    public:
        /**
         * @brief Constructor.
         *
         * @see CSpend. Without a name, it is the type.
         */
        CBuild(Action*, std::string type, i32 metal, i32 crystal, std::string name = "");

        /**
         * @brief Destructor.
         */
        virtual ~CBuild();

    protected:
        bool isNeeded();
        Enumeration::IAChoices getChoice();
};

#endif
