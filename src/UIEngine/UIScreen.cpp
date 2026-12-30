#include "UIScreen.h"
#include "UI.h"

#include <RmlUi/Core.h>

class ClickListener : public Rml::EventListener {
    public:
        ClickListener(UIScreen *s, Rml::Element *e, std::function<void()> a) : screen(s), element(e), action(a) {
            element -> AddEventListener(Rml::EventId::Click, this);
        }

        ~ClickListener() {
            element -> RemoveEventListener(Rml::EventId::Click, this);
        }

        void ProcessEvent(Rml::Event &) override {
            UI::Instance() -> addAction(screen, action);
        }

    private:
        UIScreen *screen;
        Rml::Element *element;
        std::function<void()> action;
};

UIScreen::UIScreen(const std::string &path) {
    document = UI::Instance() -> loadDocument(path);
    if (document != nullptr) document -> Show();
}

UIScreen::~UIScreen() {
    UI::Instance() -> removeActions(this);
    for (ClickListener *l : listeners) delete l;
    if (document != nullptr) document -> Close();
}

void UIScreen::onClick(const std::string &id, std::function<void()> action) {
    if (document == nullptr) return;
    Rml::Element *element = document -> GetElementById(id);
    if (element != nullptr) listeners.push_back(new ClickListener(this, element, action));
}

void UIScreen::setText(const std::string &id, const std::string &text) {
    if (document == nullptr) return;
    Rml::Element *element = document -> GetElementById(id);
    if (element != nullptr) element -> SetInnerRML(Rml::StringUtilities::EncodeRml(text));
}
