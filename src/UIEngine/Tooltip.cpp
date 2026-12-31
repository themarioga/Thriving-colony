#include "Tooltip.h"
#include <Language.h>

#include <RmlUi/Core.h>
#include <GLFW/glfw3.h>
#include <algorithm>
#include <cmath>

// Seconds
#define DELAY 0.5
#define FADE 0.4
// Between the element and the box, in dp. It is the height of the arrow
#define GAP 6

Tooltip::Tooltip(Rml::Context *c) : context(c), shownFor(nullptr) {
    document = context -> LoadDocument("media/ui/tooltip.rml");
    restart();
}

void Tooltip::restart() {
    stillSince = glfwGetTime();
}

void Tooltip::update() {
    if (document == nullptr) return;

    Rml::Element *element = context -> GetHoverElement();
    while (element != nullptr && !element -> HasAttribute("tooltip")) element = element -> GetParentNode();
    const std::string text = element != nullptr ? tr(element -> GetAttribute<Rml::String>("tooltip", "")) : "";
    const f64 time = glfwGetTime() - stillSince - DELAY;

    if (text.empty() || time < 0) {
        if (shownFor != nullptr) document -> Hide();
        shownFor = nullptr;
        return;
    }

    if (element != shownFor || text != shownText) {
        shownFor = element;
        shownText = text;
        document -> GetElementById("text") -> SetInnerRML(Rml::StringUtilities::EncodeRml(text));
        const std::string title = tr(element -> GetAttribute<Rml::String>("tooltip-title", ""));
        document -> GetElementById("title") -> SetInnerRML(Rml::StringUtilities::EncodeRml(title));
        document -> GetElementById("tooltip") -> SetClass("titled", !title.empty());
        for (const std::string resource : {"metal", "crystal"}) {
            const i32 cost = element -> GetAttribute<i32>("tooltip-" + resource, 0);
            document -> GetElementById(resource) -> SetInnerRML(std::to_string(cost));
            document -> GetElementById(resource + "-cost") -> SetClass("hidden", cost <= 0);
        }
        document -> Show(Rml::ModalFlag::None, Rml::FocusFlag::None);
        document -> PullToFront();
        place(element);
    }
    document -> GetElementById("tooltip") -> SetProperty(Rml::PropertyId::Opacity,
        Rml::Property((f32)std::min(time / FADE, 1.0), Rml::Unit::NUMBER));
}

void Tooltip::place(Rml::Element *element) {
    Rml::Element *box = document -> GetElementById("tooltip");
    Rml::Element *arrow = document -> GetElementById("arrow");
    document -> UpdateDocument();

    const Rml::Vector2f window(context -> GetDimensions());
    const Rml::Vector2f position = element -> GetAbsoluteOffset(Rml::BoxArea::Border);
    const f32 gap = GAP * context -> GetDensityIndependentPixelRatio();
    const f32 center = position.x + element -> GetOffsetWidth() / 2;

    const f32 x = std::max(std::min(center - box -> GetOffsetWidth() / 2, window.x - box -> GetOffsetWidth()), 0.0f);
    Rml::Element *area = element;
    while (area != nullptr && !area -> HasAttribute("tooltip-area")) area = area -> GetParentNode();
    if (area == nullptr) area = element;
    const f32 top = area -> GetAbsoluteOffset(Rml::BoxArea::Border).y;
    f32 y = top + area -> GetOffsetHeight() + gap;
    const bool above = y + box -> GetOffsetHeight() > window.y;
    if (above) y = std::max(top - gap - box -> GetOffsetHeight(), 0.0f);

    box -> SetClass("above", above);
    box -> SetProperty(Rml::PropertyId::Left, Rml::Property(std::round(x), Rml::Unit::PX));
    box -> SetProperty(Rml::PropertyId::Top, Rml::Property(std::round(y), Rml::Unit::PX));
    arrow -> SetProperty(Rml::PropertyId::Left, Rml::Property(std::round(center - x - gap), Rml::Unit::PX));
}
