#ifndef UISCREEN_H
#define UISCREEN_H

#include <functional>
#include <string>
#include <vector>

namespace Rml {
    class ElementDocument;
}
class ClickListener;

/**
 * @class UIScreen
 * @brief Base of each screen of the interface. It opens its document when it is created, in the
 * language in use, and closes it when it is deleted.
 */
class UIScreen {
    public:
        /**
         * @brief UIScreen constructor.
         *
         * @param std::string path of the .rml file.
         */
        UIScreen(const std::string &);
        virtual ~UIScreen();

    protected:
        /**
         * @brief Set what an element does when it is clicked. It is not done inside of the event,
         * but at the beginning of the next frame, so it can delete this screen.
         *
         * @param std::string id of the element.
         * @param std::function what it does.
         */
        void onClick(const std::string &, std::function<void()>);

        /**
         * @brief Change the text of an element.
         *
         * @param std::string id of the element.
         * @param std::string text in English. It is translated.
         */
        void setText(const std::string &, const std::string &);

    private:
        UIScreen(const UIScreen &) = delete;
        UIScreen &operator = (const UIScreen &) = delete;

        // It belongs to RmlUi. nullptr if it could not be loaded
        Rml::ElementDocument *document;
        std::vector<ClickListener*> listeners;
};

#endif
