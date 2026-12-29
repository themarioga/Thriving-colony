#ifndef COMPOSITOR_H
#define COMPOSITOR_H

struct GLFWwindow;

/**
 * @brief Ask the desktop to keep composing a full screen window. GLFW asks for the opposite, and
 * then the frames can be seen cut while the camera moves. It only has effect on X11. GLFW replaces
 * it when the window enters full screen, and it has been seen to be lost afterwards, so it has to be
 * called from time to time.
 */
void keepCompositor(GLFWwindow*);

#endif
