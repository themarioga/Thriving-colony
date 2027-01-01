#ifndef TUTORIALSCREEN_H
#define TUTORIALSCREEN_H

#include <functional>
#include <string>
#include <vector>
#include <Types.h>
#include <UIEngine/UIScreen.h>

/**
 * @class TutorialScreen
 * @brief Panel with the current step of the tutorial. Its design is in media/ui/tutorial.rml.
 */
class TutorialScreen : public UIScreen {
    public:
        /**
         * @brief TutorialScreen constructor.
         *
         * @param std::function what its button does, at the beginning of the next frame: skip the step, or go on.
         */
        TutorialScreen(std::function<void()>);

        /**
         * @brief Show another step. All the texts are already translated.
         *
         * @param std::string number of the step.
         * @param std::string title.
         * @param std::string what has to be done. It can have tags, like <em>.
         * @param std::vector objectives, none of them done. Without any, the button is the one to go on.
         */
        void setStep(const std::string &, const std::string &, const std::string &, const std::vector<std::string> &);

        /**
         * @brief Mark an objective, or take its mark away.
         */
        void setObjectiveDone(std::size_t, bool);

    private:
        struct Objective {
            std::string text;
            bool done;
        };

        std::string number;
        std::string title;
        std::string text;
        std::vector<Objective> objectives;
};

#endif
