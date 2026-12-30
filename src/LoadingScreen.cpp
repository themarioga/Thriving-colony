#include "LoadingScreen.h"

#include <RmlUi/Core/DataModelHandle.h>

LoadingScreen::LoadingScreen() {
    progress = 0;

    open("media/ui/loading.rml", "loading", [this](Rml::DataModelConstructor &model) {
        model.Bind("progress", &progress);
    });
}

void LoadingScreen::setProgress(f32 p) {
    setData("progress", progress, p);
}
