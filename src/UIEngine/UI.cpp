#include "UI.h"

#include <RmlUi/Core.h>
#include <RmlUi_Platform_GLFW.h>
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

    // Its name is also the id of the parent of all the documents, so the styles can not use it
    context = Rml::CreateContext("ui-context", Rml::Vector2i(width, height));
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

void UI::createData(const std::string &name, const std::function<void(Rml::DataModelConstructor &)> &bind) {
    Rml::DataModelConstructor model = context -> CreateDataModel(name);
    if (model) bind(model);
}

void UI::removeData(const std::string &name) {
    context -> RemoveDataModel(name);
}

void UI::dataChanged(const std::string &name, const std::string &variable) {
    Rml::DataModelConstructor model = context -> GetDataModel(name);
    if (model) model.GetModelHandle().DirtyVariable(variable);
}

void UI::addAction(UIScreen *screen, std::function<void()> action) {
    actions.emplace_back(screen, action);
}

void UI::removeActions(UIScreen *screen) {
    actions.erase(std::remove_if(actions.begin(), actions.end(),
        [screen](const std::pair<UIScreen*, std::function<void()>> &a) { return a.first == screen; }), actions.end());
}

void UI::runActions() {
    while (!actions.empty()) {
        // It is removed first, because it can delete its screen
        std::function<void()> action = actions.front().second;
        actions.pop_front();
        action();
    }
}

bool UI::isMouseOver() const {
    return context != nullptr && context -> IsMouseInteracting();
}

void UI::cursorEvent(GLFWwindow *window, f64 x, f64 y) {
    RmlGLFW::ProcessCursorPosCallback(context, window, x, y, 0);
}

void UI::buttonEvent(i32 button, i32 action, i32 mods) {
    RmlGLFW::ProcessMouseButtonCallback(context, button, action, mods);
}

void UI::scrollEvent(f64 y) {
    RmlGLFW::ProcessScrollCallback(context, y, 0);
}

void UI::keyEvent(i32 key, i32 action, i32 mods) {
    RmlGLFW::ProcessKeyCallback(context, key, action, mods);
}

void UI::charEvent(u32 character) {
    RmlGLFW::ProcessCharCallback(context, character);
}

void UI::toggleDebugger() {
#ifdef UIDEBUG
    Rml::Debugger::SetVisible(!Rml::Debugger::IsVisible());
#endif
}
