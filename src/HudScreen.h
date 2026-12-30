#ifndef HUDSCREEN_H
#define HUDSCREEN_H

#include <string>
#include <Types.h>
#include <UIEngine/UIScreen.h>

/**
 * @class HudScreen.
 * @brief Document of the HUD, with a copy of the values that it shows.
 */
class HudScreen : public UIScreen {
    public:
        HudScreen();

        /**
         * @brief Copy the resources of the player.
         */
        void updateResources();

        /**
         * @brief Show a message, already translated. It is hidden if it is empty.
         */
        void setToast(const std::string &);

    private:
        i32 metal, crystal, people, citizens, warriors, happiness;
        std::string toast;
};

#endif
