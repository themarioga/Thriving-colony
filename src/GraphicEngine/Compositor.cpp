// In its own file because Xlib defines another Window
#include "Compositor.h"
#include <GLFW/glfw3.h>

#ifdef __linux__
#define GLFW_EXPOSE_NATIVE_X11
#include <GLFW/glfw3native.h>
#include <X11/Xatom.h>

void keepCompositor(GLFWwindow *window) {
#if GLFW_VERSION_MAJOR > 3 || (GLFW_VERSION_MAJOR == 3 && GLFW_VERSION_MINOR >= 4)
    if (glfwGetPlatform() != GLFW_PLATFORM_X11) return;
#endif
    Display *display = glfwGetX11Display();
    if (display == nullptr) return;

    // 0: no preference, 1: without compositor, 2: always with compositor
    const long value = 2;
    static const Atom property = XInternAtom(display, "_NET_WM_BYPASS_COMPOSITOR", False);
    XChangeProperty(display, glfwGetX11Window(window), property,
        XA_CARDINAL, 32, PropModeReplace, (const unsigned char*) &value, 1);
    XFlush(display);
}
#else
void keepCompositor(GLFWwindow*) {}
#endif
