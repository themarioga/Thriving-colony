#ifndef ENDMENU_H
#define ENDMENU_H

#include <string>
#include <UIEngine/UIScreen.h>

/**
 * @class EndMenu.
 * @brief Menu that is shown when a match ends.
 */
class EndMenu : public UIScreen {
    public:
        /**
         * @brief EndMenu constructor.
         *
         * @param std::string result of the match, in English.
         */
        EndMenu(const std::string &);
};

#endif
