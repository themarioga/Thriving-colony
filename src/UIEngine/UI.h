#ifndef UI_H
#define UI_H

#include <string>
#include <Types.h>
#include "UISystem.h"

namespace Rml {
    class Context;
    class ElementDocument;
}
class RenderInterface_GL3;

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
};

#endif
