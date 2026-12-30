#include "HudScreen.h"
#include "Human.h"

#include <RmlUi/Core/DataModelHandle.h>

HudScreen::HudScreen() {
    metal = crystal = people = citizens = warriors = happiness = 0;

    open("media/ui/hud.rml", "hud", [this](Rml::DataModelConstructor &model) {
        model.Bind("metal", &metal);
        model.Bind("crystal", &crystal);
        model.Bind("people", &people);
        model.Bind("citizens", &citizens);
        model.Bind("warriors", &warriors);
        model.Bind("happiness", &happiness);
        model.Bind("toast", &toast);
    });
    updateResources();
}

void HudScreen::updateResources() {
    Human *human = Human::Instance();
    setData("metal", metal, human -> metalAmount);
    setData("crystal", crystal, human -> crystalAmount);
    setData("people", people, human -> getMaxPeople());
    setData("citizens", citizens, human -> getCitizens());
    setData("warriors", warriors, human -> getUnitManager() -> getUnitFighters());
    setData("happiness", happiness, human -> getHappiness());
}

void HudScreen::setToast(const std::string &text) {
    setData("toast", toast, text);
}
