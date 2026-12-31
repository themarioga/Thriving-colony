#ifndef TOOLTIP_H
#define TOOLTIP_H

#include <string>
#include <Types.h>

namespace Rml {
    class Context;
    class Element;
    class ElementDocument;
}

/**
 * @class Tooltip
 * @brief Help of the element under the cursor. Its text is the attribute "tooltip" of the element,
 * in English or already translated, and it can have several lines. With "tooltip-title" it is a panel
 * with that title, and with the costs of "tooltip-metal" and "tooltip-crystal". It is shown next to the
 * element, or next to its ancestor with "tooltip-area" if it has one.
 */
class Tooltip {
    public:
        /**
         * @brief Tooltip constructor.
         *
         * @param Rml::Context* where it is shown.
         */
        Tooltip(Rml::Context *);

        /**
         * @brief The user has moved the cursor or pressed something, so it has to wait again.
         */
        void restart();

        /**
         * @brief Show or hide it. It has to be called once per frame.
         */
        void update();

    private:
        // Put it under the element, or over it if there is no room, and always inside of the window
        void place(Rml::Element *);

        Rml::Context *context;
        // It belongs to RmlUi. nullptr if it could not be loaded
        Rml::ElementDocument *document;

        // Time since which nothing has moved
        f64 stillSince;
        // What is shown. The element is only used to compare it
        Rml::Element *shownFor;
        std::string shownText;
};

#endif
