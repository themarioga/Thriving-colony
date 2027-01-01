#ifndef HUD_H
#define HUD_H

#include <Types.h>
#include "HudScreen.h"
#include "LoadingScreen.h"
#include <IOEngine/Timer.h>

#include <string>
#include <queue>

/**
 * @class Hud.
 * @brief Create a Hud type object. Singleton class.
 */
class Hud {

    public:
        /**
		 * @brief Get the instance of the class. If it doesn't exist, create a new instance.
         * 
         * @return Pointer to a Hud object that will be the value of pinstance variable.
		 */
        static Hud* Instance();

        /**
		 * @brief Initialize all variables.
		 */
        void Init();

        /**
		 * @brief Update timers.
		 */
        void Update();

        /**
		 * @brief Delete all variables.
		 */
        void CleanUp();

        /**
         * @brief Enable the tab pssaed by parameter.
         * 
         * @param std::string is the type of building of the tab that is going to be enabled.
         */
        void enableTab(std::string);

        /**
         * @brief Disable the tab passed by parameter.
         * 
         * @param std::string is the type of building of the tab that is going to be disabled.
         */
        void disableTab(std::string);

        /**
         * @brief Show the panel of the city.
         */
        void showPopup();

        /**
         * @brief Show the panel of the city, in the tab passed by parameter.
         * 
         * @param std::string is the type of building of the tab that is going to be shown.
         */
        void showPopup(std::string);

        /**
         * @brief Hide the panel of the city.
         */
        void hidePopup();

        /**
         * @brief Add the troop passed by parameter to the list of troops in the command center.
         * 
         * @param i32 is the identifier number of the troop.
         * @param std::string is the type of the unit.
         */
        void addTroopToHall(i32, std::string);

        /**
         * @brief Remove the troop passed by parameter from the list of troops in the command center.
         * 
         * @param i32 is the identifier number of the troop.
         */
        void removeTroopFromHall(i32);

        /**
         * @brief Add the troop passed by parameter to the queue of troops that are going to be trained.
         * 
         * @param i32 is the identifier number of the troop.
         * @param std::string is the type of the unit.
         */
        void addTroopToQueue(i32, std::string);

        /**
         * @brief Modify the progress of training of the troop passed by parameter.
         * 
         * @param i32 is the identifier of the troop.
         * @param f32 is the new value of the progress of training of the troop.
         */
        void modifyTroopFromQueue(i32, f32);

        /**
         * @brief Remove the troop passed by parameter from the queue of troops that are going to be trained.
         * 
         * @param i32 is the identifier number of the troop.
         */
        void removeTroopFromQueue(i32);

        /**
         * @brief Get if there is or not any pop up opened.
         * 
         * @return Trues if there is any pop up opened and false in other case.
         */
        bool getPopUpOpen();
        
        /**
         * @brief Show or hide the button passed by parameter.
         * 
         * @param std::string is the type of the button that is going to be shown or hidden.
         * @param False to be hidden or true to be shown.
         */
        void setButtonStatus(std::string, bool);

		/**
		 * @brief add toast notification to queue
		 * @param string
		 */
		void addToastToQueue(std::string);

		/**
		 * @brief Show what can be done while the player places a building. It is hidden if it is empty.
		 */
		void setBuildingHint(const std::string &);

		/**
		 * @brief Make a button beat, to show the player what to press.
		 *
		 * @param std::string type of a building or of a troop, or "deploy". None if it is empty.
		 */
		void setHighlight(const std::string &);

		/**
		 * @brief Change the progress of the loading bar, from 0 to 1.
		 */
		void setProgressBar(f32);

		/**
		 * @brief Show or hide the loading bar.
		 */
		void showProgressBar(bool);

    protected:
        /**
         * @brief Hud constructor.
         */
        Hud();

        /**
         * @brief Hud destructor.
         */
        ~Hud();

    private:
        //Pointer to the only instance of Hud class.
        static Hud* pinstance;

        // Messages that have not been shown yet
        std::queue<std::string> notificationQueue;

        // Document of the HUD. Only while there is a match
        HudScreen *screen;

        // Only while the map is loading
        LoadingScreen *loadingScreen;

        // Time that controls when the player's resources will be updated.
        Timer *playerTimer;

        // Time that each message is shown.
        Timer *toastTimer;
};

#endif