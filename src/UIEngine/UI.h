#ifndef UI_H
#define UI_H

#include <deque>
#include <functional>
#include <map>
#include <memory>
#include <string>
#include <utility>
#include <Types.h>
#include "Tooltip.h"
#include "UISystem.h"

namespace Rml {
    class Context;
    class DataModelConstructor;
    class DataTypeRegister;
    class ElementDocument;
}
class RenderInterface_GL3;
class UIScreen;
struct GLFWwindow;

/**
 * @class UI
 * @brief Interface made with RmlUi. It is the only one that knows its context.
 */
class UI {
    public:
        static UI* Instance();

        /**
         * @brief Start RmlUi and load the fonts. The window has to exist.
         *
         * @param i32 width of the window in pixels.
         * @param i32 height of the window in pixels.
         */
        void Init(i32, i32);

        /**
         * @brief Close all the documents and RmlUi. It has to be called before closing the window.
         */
        void CleanUp();

        /**
         * @brief Adapt the interface to the size of the window, in pixels. It is designed for 1280x720.
         */
        void resize(i32, i32);

        /**
         * @brief Update the interface and draw it over what is already in the window. The state of
         * OpenGL is left as it was.
         */
        void Render();

        /**
         * @brief Load a document, which is hidden until its Show() is called.
         *
         * @param std::string path of the .rml file.
         * @return Rml::ElementDocument* nullptr if it could not be loaded.
         */
        Rml::ElementDocument *loadDocument(const std::string &);

        /**
         * @brief Create a data model. It has to be done before loading the document that uses it.
         *
         * @param std::string name of the model.
         * @param std::function gives the variables to the model.
         */
        void createData(const std::string &, const std::function<void(Rml::DataModelConstructor &)> &);

        /**
         * @brief Remove a data model. Its variables are not used any more.
         */
        void removeData(const std::string &);

        /**
         * @brief Show the new value of a variable of a model.
         */
        void dataChanged(const std::string &, const std::string &);

        /**
         * @brief Leave something to be done at the beginning of the next frame.
         *
         * @param UIScreen* who asks for it. If it is deleted before, it is not done.
         * @param std::function what to do.
         */
        void addAction(UIScreen *, std::function<void()>);

        /**
         * @brief Forget what a screen has asked for.
         */
        void removeActions(UIScreen *);

        /**
         * @brief Do what the screens have asked for. It is not called while a map is loading.
         */
        void runActions();

        /**
         * @brief Know if the cursor is over the interface, and not over the game.
         */
        bool isMouseOver() const;

        // Events of GLFW, with its same parameters
        void cursorEvent(GLFWwindow *, f64, f64);
        void buttonEvent(i32, i32, i32);
        void scrollEvent(f64);
        void keyEvent(i32, i32, i32);
        void charEvent(u32);

        /**
         * @brief Show or hide the debugger of RmlUi. It only exists if the game is compiled with UIDEBUG.
         */
        void toggleDebugger();

    private:
        UI();
        ~UI();
        UI(const UI &) = delete;
        UI &operator = (const UI &) = delete;

        // Whether there is something to draw
        bool isAnyVisible() const;

        static UI *pinstance;

        UISystem system;
        RenderInterface_GL3 *renderer;
        // It belongs to RmlUi
        Rml::Context *context;
        Tooltip *tooltip;
        // Types of the variables of each model. They are declared again each time that it is created
        std::map<std::string, std::unique_ptr<Rml::DataTypeRegister>> dataTypes;

        std::deque<std::pair<UIScreen*, std::function<void()>>> actions;
};

#endif
