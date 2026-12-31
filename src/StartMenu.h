#ifndef STARTMENU_H
#define STARTMENU_H

#include <string>
#include <vector>
#include <Types.h>
#include <GraphicEngine/Video.h>
#include <UIEngine/UIScreen.h>

/**
 * @class StartMenu.
 * @brief Main menu, with the options of the game and the ones of a new match.
 */
class StartMenu : public UIScreen {
    public:
        /**
         * @brief StartMenu constructor.
         */
        StartMenu();

        /**
         * @brief StartMenu destructor.
         */
        ~StartMenu();

    private:
        // Fill the document and set what its buttons do
        void setContent();
        // Show only one of the menus: main, options or play
        void showMenu(const std::string &);
        // Save the options and use them
        void acceptOptions();
        void chooseRace(i32);
        // Light the button of the chosen race. Their ids are the names of the races
        void showRace();
        void chooseMap(i32);

        std::vector<std::string> races;
        std::vector<std::string> maps;
        std::vector<std::string> mapPaths;
        // Chosen ones for the next match
        i32 race;
        i32 map;

#ifdef USEVIDEO
        Video *video;
#endif
};

#endif
