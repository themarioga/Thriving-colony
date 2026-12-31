#ifndef UISCREEN_H
#define UISCREEN_H

#include <functional>
#include <string>
#include <vector>
#include <Types.h>

namespace Rml {
    class DataModelConstructor;
    class Element;
    class ElementDocument;
    class ElementFormControlSelect;
}
class ScreenListener;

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
         * @brief UIScreen constructor for the screens with data. They have to call open() in their
         * constructor, when their variables already exist.
         */
        UIScreen();

        /**
         * @brief Open a document with data.
         *
         * @param std::string path of the .rml file.
         * @param std::string name of its data-model.
         * @param std::function gives the variables of the screen to the model.
         */
        void open(const std::string &, const std::string &, std::function<void(Rml::DataModelConstructor &)>);

        /**
         * @brief Give the model something that the elements can do with data-event-click. As in
         * onClick(), it is done at the beginning of the next frame.
         *
         * @param Rml::DataModelConstructor& model.
         * @param std::string name in the document.
         * @param std::function what it does with the parameter written in the document.
         */
        void bindAction(Rml::DataModelConstructor &, const std::string &, std::function<void(const std::string &)>);

        /**
         * @brief Change a variable of the model, and what shows it.
         *
         * @param std::string name in the document.
         * @param T& variable given to the model.
         * @param T new value.
         */
        template <typename T>
        void setData(const std::string &name, T &variable, const T &value) {
            if (variable == value) return;
            variable = value;
            dataChanged(name);
        }

        /**
         * @brief Show again a variable of the model that has been changed without setData().
         */
        void dataChanged(const std::string &);

        /**
         * @brief Set what an element does when it is clicked. It is not done inside of the event,
         * but at the beginning of the next frame, so it can delete this screen.
         *
         * @param std::string id of the element.
         * @param std::function what it does.
         */
        void onClick(const std::string &, std::function<void()>);

        /**
         * @brief Set what is done when another option of a list is chosen. As in onClick(), it is
         * done at the beginning of the next frame.
         *
         * @param std::string id of the list.
         * @param std::function what it does.
         */
        void onChange(const std::string &, std::function<void()>);

        /**
         * @brief Show or hide an element.
         */
        void setVisible(const std::string &, bool);

        /**
         * @brief Add a class to an element, or remove it.
         *
         * @param std::string id of the element.
         * @param std::string class.
         * @param bool true to add it.
         */
        void setClass(const std::string &, const std::string &, bool);

        /**
         * @brief Set the options of a list.
         *
         * @param std::string id of the list.
         * @param std::vector texts in English. They are translated.
         * @param i32 position of the selected one.
         */
        void setOptions(const std::string &, const std::vector<std::string> &, i32);

        /**
         * @brief Select an option of a list by its position.
         */
        void setSelected(const std::string &, i32);

        /**
         * @brief Get the position of the selected option of a list, or -1.
         */
        i32 getSelected(const std::string &) const;

        /**
         * @brief Open the document again, as it is in its file. What the elements do has to be set again.
         */
        void reload();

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

        void open();
        void close();
        // nullptr if there is not any
        Rml::Element *getElement(const std::string &) const;
        Rml::ElementFormControlSelect *getList(const std::string &) const;

        std::string path;
        // Empty if it has no data
        std::string model;
        std::function<void(Rml::DataModelConstructor &)> bindData;
        // It belongs to RmlUi. nullptr if it could not be loaded
        Rml::ElementDocument *document;
        std::vector<ScreenListener*> listeners;
};

#endif
