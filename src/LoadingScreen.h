#ifndef LOADINGSCREEN_H
#define LOADINGSCREEN_H

#include <Types.h>
#include <UIEngine/UIScreen.h>

/**
 * @class LoadingScreen.
 * @brief Progress bar shown while a map is loading.
 */
class LoadingScreen : public UIScreen {
    public:
        LoadingScreen();

        /**
         * @brief Change the progress, from 0 to 1.
         */
        void setProgress(f32);

    private:
        f32 progress;
};

#endif
