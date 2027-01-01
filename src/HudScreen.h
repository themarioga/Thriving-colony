#ifndef HUDSCREEN_H
#define HUDSCREEN_H

#include <string>
#include <vector>
#include <Types.h>
#include <UIEngine/UIScreen.h>

/**
 * @class HudScreen.
 * @brief Document of the HUD: resources, messages, buttons of the buildings and panel of the city.
 * It has a copy of the values that it shows.
 */
class HudScreen : public UIScreen {
    public:
        HudScreen();

        /**
         * @brief Copy the resources of the player, and see what can be paid with them.
         */
        void updateResources();

        /**
         * @brief Show a message, already translated. It is hidden if it is empty.
         */
        void setToast(const std::string &);

        /**
         * @brief Show the controls of the building that is being placed. It is hidden if it is empty.
         */
        void setHint(const std::string &);

        /**
         * @brief Make the button of a building or of a troop beat, or the one to deploy, with "deploy". If it
         * can not be seen, the one that beats is the button that leads to it.
         */
        void setHighlight(const std::string &);

        /**
         * @brief Show or hide a button of the buildings, and what is empty or not because of it.
         *
         * @param std::string type of the building, or "expandableTerrain".
         * @param bool true to show it.
         */
        void setButtonVisible(const std::string &, bool);

        /**
         * @brief Open or close the panel of the city, in the last tab.
         */
        void setCityOpen(bool);
        bool isCityOpen() const;

        /**
         * @brief Open the panel of the city in the tab of a building. It does nothing if it has no tab.
         */
        void openCity(const std::string &);

        /**
         * @brief Set whether a building that trains troops is built.
         */
        void setBuildingActive(const std::string &, bool);

        // Troops in the town hall: id and type
        void addTroopToHall(i32, const std::string &);
        void removeTroopFromHall(i32);

        // Troops in training: id and type, and progress from 0 to 1
        void addTroopToQueue(i32, const std::string &);
        void setTroopProgress(i32, f32);
        void removeTroopFromQueue(i32);

    private:
        // Something that can be bought
        struct Button {
            std::string type;
            std::string text;
            std::string tooltip;
            i32 metal;
            i32 crystal;
            i32 citizens;
            // Pictures when it can be paid and when it can not
            std::string icon;
            std::string iconOff;
            bool visible;
            bool affordable;
            // What there is not enough of
            bool metalMissing;
            bool crystalMissing;
            bool citizensMissing;
        };

        struct Group {
            std::string type;
            std::string title;
            std::vector<Button> buttons;
            bool visible;
        };

        struct QueuedTroop {
            i32 id;
            std::string name;
            std::string icon;
            // From 0 to 100
            i32 progress;
        };

        // Building that trains troops
        struct Trainer {
            std::string type;
            std::string name;
            std::string icon;
            bool active;
            std::vector<Button> units;
            std::vector<QueuedTroop> queue;
        };

        struct HallTroop {
            i32 id;
            std::string name;
            std::string icon;
        };

        void createButtons();
        // Set what can be paid. It returns whether something has changed
        bool updateButton(Button &, bool);
        void updateButtons();
        // What the buttons do
        void pressButton(const std::string &);
        void pressCity(const std::string &);

        i32 metal, crystal, people, citizens, warriors, happiness;
        std::string toast;
        std::string hint;
        // Type of the button that beats, "bar" for the one that opens the bar, "panel" for the one of the city,
        // "deploy", or "tab-" and the type of a trainer or "main"
        std::string highlight;

        std::vector<Group> groups;
        bool anyGroup;
        // The button that opens the panel of the city
        bool panelVisible;
        std::string hallIcon;
        // The bar of the buildings can be hidden
        bool barOpen;

        bool cityOpen;
        // 0 is the town hall, and then the trainers
        i32 tab;
        std::vector<Trainer> trainers;
        std::vector<HallTroop> hall;
        // Id of the troop of the town hall that would be deployed. There is always one if there are troops
        i32 chosenTroop;
};

#endif
