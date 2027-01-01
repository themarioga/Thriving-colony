#include "TutorialScreen.h"

#include <RmlUi/Core/DataModelHandle.h>

TutorialScreen::TutorialScreen(std::function<void()> next) {
    open("media/ui/tutorial.rml", "tutorial", [this, next](Rml::DataModelConstructor &model) {
        model.Bind("number", &number);
        model.Bind("title", &title);
        model.Bind("text", &text);

        if (auto objective = model.RegisterStruct<Objective>()) {
            objective.RegisterMember("text", &Objective::text);
            objective.RegisterMember("done", &Objective::done);
        }
        model.RegisterArray<std::vector<Objective>>();
        model.Bind("objectives", &objectives);

        bindAction(model, "next", [next](const std::string &) { next(); });
    });
}

void TutorialScreen::setStep(const std::string &newNumber, const std::string &newTitle, const std::string &newText, const std::vector<std::string> &newObjectives) {
    setData("number", number, newNumber);
    setData("title", title, newTitle);
    setData("text", text, newText);
    objectives.clear();
    for (const std::string &o : newObjectives) objectives.push_back({o, false});
    dataChanged("objectives");
}

void TutorialScreen::setObjectiveDone(std::size_t i, bool done) {
    if (i >= objectives.size() || objectives[i].done == done) return;
    objectives[i].done = done;
    dataChanged("objectives");
}
