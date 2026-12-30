#include "UI.h"

#include <RmlUi/Core.h>
#include <RmlUi_Renderer_GL3.h>
#ifdef UIDEBUG
#include <RmlUi/Debugger.h>
#endif

#include <GL/gl.h>
#include <GL/glext.h>
#include <algorithm>
#include <cstdlib>
#include <iostream>

// What RmlUi changes and does not restore
class GLState {
    public:
        GLState() {
            glGetIntegerv(GL_CURRENT_PROGRAM, &program);
            glGetIntegerv(GL_VERTEX_ARRAY_BINDING, &vertexArray);
            glGetIntegerv(GL_ARRAY_BUFFER_BINDING, &buffer);
            glGetIntegerv(GL_ACTIVE_TEXTURE, &unit);
            // RmlUi only uses the first one
            glActiveTexture(GL_TEXTURE0);
            glGetIntegerv(GL_TEXTURE_BINDING_2D, &texture);
            glActiveTexture(unit);
        }

        ~GLState() {
            glUseProgram(program);
            glBindVertexArray(vertexArray);
            glBindBuffer(GL_ARRAY_BUFFER, buffer);
            glActiveTexture(GL_TEXTURE0);
            glBindTexture(GL_TEXTURE_2D, texture);
            glActiveTexture(unit);
        }

    private:
        GLint program, vertexArray, buffer, unit, texture;
};

UI* UI::pinstance = 0;

UI* UI::Instance() {
    if (pinstance == 0) {
        pinstance = new UI();
    }
    return pinstance;
}

UI::UI() {
    renderer = nullptr;
    context = nullptr;
}

UI::~UI() {

}

void UI::Init(i32 width, i32 height) {
    GLState state;

    Rml::String message;
    if (!RmlGL3::Initialize(&message)) {
        std::cerr << "Error al iniciar la interfaz: " << message << std::endl;
        exit(1);
    }

    renderer = new RenderInterface_GL3();
    Rml::SetSystemInterface(&system);
    Rml::SetRenderInterface(renderer);

    if (!*renderer || !Rml::Initialise()) {
        std::cerr << "Error al iniciar la interfaz" << std::endl;
        exit(1);
    }

    context = Rml::CreateContext("main", Rml::Vector2i(width, height));
    if (context == nullptr) {
        std::cerr << "Error al iniciar la interfaz" << std::endl;
        exit(1);
    }

    for (const char *font : {"media/ui/fonts/Roboto-Regular.ttf", "media/ui/fonts/Roboto-Bold.ttf"}) {
        Rml::LoadFontFace(font);
    }

#ifdef UIDEBUG
    Rml::Debugger::Initialise(context);
#endif

    resize(width, height);
}

void UI::CleanUp() {
    if (context == nullptr) return;

    // It also destroys the context
    Rml::Shutdown();
    context = nullptr;

    delete renderer;
    renderer = nullptr;
    RmlGL3::Shutdown();
}

void UI::resize(i32 width, i32 height) {
    if (context == nullptr) return;

    renderer -> SetViewport(width, height);
    context -> SetDimensions(Rml::Vector2i(width, height));
    context -> SetDensityIndependentPixelRatio(std::min(width / 1280.0f, height / 720.0f));
}

bool UI::isAnyVisible() const {
    for (i32 i = 0; i < context -> GetNumDocuments(); i++) {
        if (context -> GetDocument(i) -> IsVisible()) return true;
    }
    return false;
}

void UI::Render() {
    if (context == nullptr) return;

    // Also Update() can use OpenGL, to load textures
    GLState state;
    context -> Update();
    if (!isAnyVisible()) return;

    renderer -> BeginFrame();
    context -> Render();
    renderer -> EndFrame();
}

Rml::ElementDocument *UI::loadDocument(const std::string &path) {
    return context -> LoadDocument(path);
}

void UI::toggleDebugger() {
#ifdef UIDEBUG
    Rml::Debugger::SetVisible(!Rml::Debugger::IsVisible());
#endif
}
