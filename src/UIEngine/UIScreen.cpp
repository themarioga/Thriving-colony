#include "UIScreen.h"
#include "UI.h"

#include <RmlUi/Core.h>
#include <RmlUi/Core/Elements/ElementFormControlSelect.h>

class ScreenListener : public Rml::EventListener {
    public:
        ScreenListener(UIScreen *s, Rml::Element *e, Rml::EventId i, std::function<void()> a) : screen(s), element(e), event(i), action(a) {
            element -> AddEventListener(event, this);
        }

        ~ScreenListener() {
            element -> RemoveEventListener(event, this);
        }

        void ProcessEvent(Rml::Event &) override {
            UI::Instance() -> addAction(screen, action);
        }

    private:
        UIScreen *screen;
        Rml::Element *element;
        Rml::EventId event;
        std::function<void()> action;
};

UIScreen::UIScreen() : document(nullptr) {

}

UIScreen::UIScreen(const std::string &p) : path(p), document(nullptr) {
    open();
}

UIScreen::~UIScreen() {
    close();
}

void UIScreen::open(const std::string &p, const std::string &m, std::function<void(Rml::DataModelConstructor &)> bind) {
    path = p;
    model = m;
    bindData = bind;
    open();
}

void UIScreen::open() {
    // The document looks for its model when it is loaded
    if (!model.empty()) UI::Instance() -> createData(model, bindData);
    document = UI::Instance() -> loadDocument(path);
    if (document != nullptr) document -> Show();
}

void UIScreen::close() {
    UI::Instance() -> removeActions(this);
    for (ScreenListener *l : listeners) delete l;
    listeners.clear();
    if (document != nullptr) document -> Close();
    document = nullptr;
    if (!model.empty()) UI::Instance() -> removeData(model);
}

void UIScreen::bindAction(Rml::DataModelConstructor &data, const std::string &name, std::function<void(const std::string &)> action) {
    data.BindEventCallback(name, [this, action](Rml::DataModelHandle, Rml::Event &, const Rml::VariantList &parameters) {
        const std::string parameter = parameters.empty() ? "" : parameters[0].Get<Rml::String>();
        UI::Instance() -> addAction(this, [action, parameter] { action(parameter); });
    });
}

void UIScreen::dataChanged(const std::string &name) {
    UI::Instance() -> dataChanged(model, name);
}

void UIScreen::reload() {
    close();
    open();
}

Rml::Element *UIScreen::getElement(const std::string &id) const {
    return document != nullptr ? document -> GetElementById(id) : nullptr;
}

Rml::ElementFormControlSelect *UIScreen::getList(const std::string &id) const {
    return rmlui_dynamic_cast<Rml::ElementFormControlSelect*>(getElement(id));
}

void UIScreen::onClick(const std::string &id, std::function<void()> action) {
    Rml::Element *element = getElement(id);
    if (element != nullptr) listeners.push_back(new ScreenListener(this, element, Rml::EventId::Click, action));
}

void UIScreen::onChange(const std::string &id, std::function<void()> action) {
    Rml::Element *element = getElement(id);
    if (element != nullptr) listeners.push_back(new ScreenListener(this, element, Rml::EventId::Change, action));
}

void UIScreen::setVisible(const std::string &id, bool visible) {
    setClass(id, "hidden", !visible);
}

void UIScreen::setClass(const std::string &id, const std::string &name, bool active) {
    Rml::Element *element = getElement(id);
    if (element != nullptr) element -> SetClass(name, active);
}

void UIScreen::setOptions(const std::string &id, const std::vector<std::string> &options, i32 selected) {
    Rml::ElementFormControlSelect *list = getList(id);
    if (list == nullptr) return;

    list -> RemoveAll();
    for (std::size_t i = 0; i < options.size(); i++) {
        list -> Add(Rml::StringUtilities::EncodeRml(options[i]), std::to_string(i));
    }
    list -> SetSelection(selected);
}

void UIScreen::setSelected(const std::string &id, i32 selected) {
    Rml::ElementFormControlSelect *list = getList(id);
    if (list != nullptr) list -> SetSelection(selected);
}

i32 UIScreen::getSelected(const std::string &id) const {
    Rml::ElementFormControlSelect *list = getList(id);
    return list != nullptr ? list -> GetSelection() : -1;
}

void UIScreen::setText(const std::string &id, const std::string &text) {
    Rml::Element *element = getElement(id);
    if (element != nullptr) element -> SetInnerRML(Rml::StringUtilities::EncodeRml(text));
}
