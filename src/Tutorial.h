#ifndef TUTORIAL_H
#define TUTORIAL_H

#include <functional>
#include <string>
#include <vector>
#include <Types.h>
#include <MathEngine/Vector2.h>
#include "TutorialScreen.h"

/**
 * @class Tutorial
 * @brief Steps that teach how to play. They look at the state of the game to know what the player has
 * done, so the rest of the game does not know about them. It only exists in the maps with "tutorial".
 */
class Tutorial {
    public:
        Tutorial();
        ~Tutorial();

        /**
         * @brief Check the objectives of the current step, and go to the next one when all of them are done.
         */
        void Update();

    private:
        Tutorial(const Tutorial &) = delete;
        Tutorial &operator = (const Tutorial &) = delete;

        enum Kind {
            // To do something, that is checked with a function
            Do,
            // To order a building, and to have it finished
            Build,
            Finish,
            // To have a troop, in the town hall or in the map
            Train
        };

        // They are checked in each frame, so they can also stop being done
        struct Objective {
            std::string text;
            Kind kind;
            // Of the building, or of the troop that is proposed: any other one is also right
            std::string type;
            // Only for Do
            std::function<bool()> done;
        };

        // The texts are in English. The controls go between <em> and </em>
        struct Step {
            std::string title;
            std::string text;
            // Without any, the step only informs, and the player goes on with the button
            std::vector<Objective> objectives;
            // Types of the buildings that can be built from this step on
            std::vector<std::string> buildings;
        };

        // What the camera has done since the step started
        struct CameraUse {
            f32 moved = 0;
            f32 turned = 0;
            f32 tilted = 0;
            bool zoomedIn = false;
            bool zoomedOut = false;
            bool centered = false;
        };

        void createSteps();
        void startStep(std::size_t);
        void watchCamera();

        bool isDone(const Objective &) const;
        // Done, or on the way without the player doing anything else
        bool isOrdered(const Objective &) const;
        // Give what is needed for an objective if the player does not have it
        void help(const Objective &);
        // Go to the next step. What the next ones need of this one is given already done
        void skip();
        void give(const Objective &);

        std::vector<Step> steps;
        // Equal to the amount of steps when it has ended
        std::size_t current;
        // Seconds since all the objectives are done, to see them marked before the next step
        f32 doneTime;

        CameraUse camera;
        // In the last frame
        Vector2<f32> lastTarget;
        Vector2<f32> lastRotation;
        f32 lastZoom;

        // nullptr when it has ended
        TutorialScreen *screen;
};

#endif
