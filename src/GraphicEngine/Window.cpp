#include "Window.h"
#include "Compositor.h"
#include <Settings.h>
#include <UIEngine/UI.h>
#include <cmath>
#include <cstdlib>
#include <sstream>

// Resolutions of the game
static const Resolution RESOLUTIONS[] = {
    {"HD Ready", 1280, 720},
    {"Full HD", 1920, 1080},
    {"2K", 2560, 1440},
    {"4K", 3840, 2160}
};

// Height that is left free over the game for the title bar, when it is in a window
static const i32 TITLE_BAR = 40;

// It is saved as 1920x1080, followed by "window" if it is not in full screen
static bool loadResolution(i32 &width, i32 &height, bool &windowed) {
    std::istringstream setting(loadSetting("resolution"));
    char x = 0;
    if (!(setting >> width >> x >> height) || x != 'x') return false;

    std::string mode;
    windowed = (setting >> mode) && mode == "window";
    return true;
}

static void saveResolution(const Resolution &r, bool windowed) {
    saveSetting("resolution", std::to_string(r.width) + "x" + std::to_string(r.height) + (windowed ? " window" : ""));
}

// nanogui does not have a public method to change the scale
class ScaledScreen : public nanogui::Screen {
    public:
        void setScale(f32 s) { mPixelRatio = s; }
};

Window* Window::pinstance = 0;

Window* Window::Instance() {
    if (pinstance == 0) {
        pinstance = new Window();
    }
    return pinstance;
}

Window::Window() {
    closeWindow = false;
    currentResolution = 0;
    windowed = false;
    sceneBuffers[0] = 0;
    lastKeepCompositor = 0;
    
    if (!glfwInit()) {
		std::cerr << "Error al inicializar GLFW" << std::endl;
		exit(0);
	}
    // It gives the monitor its resolution back, also if the game ends with exit()
    std::atexit(glfwTerminate);

    // Init last delta time
    lastDeltaTime = 0.014;
    deltaTime = 0.014;
    dtThen = 0;
}

Window::~Window() {
	glDeleteVertexArrays(1, &VAO);
    //ToDo: destructor
}

void Window::loadResolutions() {
    GLFWmonitor *monitor = glfwGetPrimaryMonitor();
    const GLFWvidmode *screen = glfwGetVideoMode(monitor);
    if (screen == nullptr) {
        std::cerr << "Error: no se ha encontrado ningun monitor" << std::endl;
        glfwTerminate();
        exit(1);
    }

    resolutions.clear();
    for (const Resolution &r : RESOLUTIONS) {
        if (r.width <= screen->width && r.height <= screen->height) resolutions.push_back(r);
    }
    if (resolutions.empty()) resolutions.push_back({"Monitor", screen->width, screen->height});

    currentResolution = 0;
    i32 best = -1;
    for (std::size_t i = 0; i < resolutions.size(); i++) {
        i32 difference = std::abs(resolutions[i].width - screen->width) + std::abs(resolutions[i].height - screen->height);
        if (best < 0 || difference < best) {
            best = difference;
            currentResolution = i;
        }
    }

    // The one of the player, if this monitor can show it
    i32 width = 0, height = 0;
    if (!loadResolution(width, height, windowed)) return;
    for (std::size_t i = 0; i < resolutions.size(); i++) {
        if (resolutions[i].width == width && resolutions[i].height == height) currentResolution = i;
    }
    if (windowed) currentResolution = fitInDesktop(currentResolution);
}

const std::vector<Resolution>& Window::getResolutions() const {
    return resolutions;
}

i32 Window::getCurrentResolution() const {
    return currentResolution;
}

bool Window::isWindowed() const {
    return windowed;
}

bool Window::isFocused() const {
    return glfwGetWindowAttrib(window, GLFW_FOCUSED);
}

i32 Window::fitInDesktop(i32 r) const {
    i32 x, y, width, height;
    glfwGetMonitorWorkarea(glfwGetPrimaryMonitor(), &x, &y, &width, &height);

    // They go from the smallest to the biggest
    while (r > 0 && (resolutions[r].width > width || resolutions[r].height + TITLE_BAR > height)) r--;
    return r;
}

void Window::getWindowPosition(i32 &x, i32 &y) const {
    i32 width, height;
    glfwGetMonitorWorkarea(glfwGetPrimaryMonitor(), &x, &y, &width, &height);

    x += std::max(0, (width - resolutions[currentResolution].width) / 2);
    y += TITLE_BAR + std::max(0, (height - TITLE_BAR - resolutions[currentResolution].height) / 2);
}

void Window::setResolution(i32 r, bool inWindow) {
    if (r < 0 || r >= (i32)resolutions.size()) return;
    if (inWindow) r = fitInDesktop(r);
    if (r == currentResolution && inWindow == windowed) return;
    currentResolution = r;
    windowed = inWindow;

    const Resolution &size = resolutions[r];
    if (windowed) {
        i32 x, y;
        getWindowPosition(x, y);
        glfwSetWindowMonitor(window, nullptr, x, y, size.width, size.height, GLFW_DONT_CARE);
        // It uses the current size of the window, that can still be the one of the full screen
        glfwSetWindowAttrib(window, GLFW_RESIZABLE, GL_FALSE);
        glfwSetWindowSize(window, size.width, size.height);
    } else if (glfwGetWindowMonitor(window) == nullptr) {
        // Before, or GNOME does not accept the full screen
        glfwSetWindowAttrib(window, GLFW_RESIZABLE, GL_TRUE);
        // With the mode that the monitor already has. If it changed, GNOME would move the window
        // to another monitor
        GLFWmonitor *monitor = glfwGetPrimaryMonitor();
        const GLFWvidmode *mode = glfwGetVideoMode(monitor);
        glfwSetWindowMonitor(window, monitor, 0, 0, mode->width, mode->height, mode->refreshRate);
    }
    // If the size of the window changes later, it is called again by GLFW
    glfwGetFramebufferSize(window, &screenWidth, &screenHeight);
    resize(screenWidth, screenHeight);

    keepCompositor(window);
    saveResolution(resolutions[r], windowed);
}

void Window::scaleGUI() {
    static_cast<ScaledScreen*>(gui) -> setScale(std::min(screenWidth / 1280.0f, screenHeight / 720.0f));
    gui -> resizeCallbackEvent(screenWidth, screenHeight);
}

void Window::setSize(i32 width, i32 height) {
    screenWidth = width;
    screenHeight = height;

    if (windowed) {
        windowWidth = width;
        windowHeight = height;
    } else {
        // With the proportions of the monitor
        windowHeight = resolutions[currentResolution].height;
        windowWidth = std::lround((f64)windowHeight * width / height);
    }
    screenCenter.set(windowWidth/2, windowHeight/2);
}

void Window::resize(i32 width, i32 height) {
    // It has no size while it is minimized
    if (width <= 0 || height <= 0) return;

    setSize(width, height);
    engine -> setWindowSize(windowWidth, windowHeight);
    createSceneBuffer();
    scaleGUI();
    UI::Instance() -> resize(screenWidth, screenHeight);
    triggerResizeCallback(windowWidth, windowHeight);
}

void Window::createSceneBuffer() {
    if (sceneBuffers[0] == 0) {
        glGenFramebuffers(2, sceneBuffers);
        glGenRenderbuffers(3, sceneTargets);
    }

    i32 samples = 0;
    glGetIntegerv(GL_MAX_SAMPLES, &samples);
    samples = std::min(samples, 4);

    // Where the engine draws
    glBindFramebuffer(GL_FRAMEBUFFER, sceneBuffers[0]);
    glBindRenderbuffer(GL_RENDERBUFFER, sceneTargets[0]);
    glRenderbufferStorageMultisample(GL_RENDERBUFFER, samples, GL_RGBA8, windowWidth, windowHeight);
    glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_RENDERBUFFER, sceneTargets[0]);
    glBindRenderbuffer(GL_RENDERBUFFER, sceneTargets[1]);
    glRenderbufferStorageMultisample(GL_RENDERBUFFER, samples, GL_DEPTH24_STENCIL8, windowWidth, windowHeight);
    glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_STENCIL_ATTACHMENT, GL_RENDERBUFFER, sceneTargets[1]);

    // The same without multisampling: OpenGL can not remove it and change the size at the same time
    glBindFramebuffer(GL_FRAMEBUFFER, sceneBuffers[1]);
    glBindRenderbuffer(GL_RENDERBUFFER, sceneTargets[2]);
    glRenderbufferStorage(GL_RENDERBUFFER, GL_RGBA8, windowWidth, windowHeight);
    glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_RENDERBUFFER, sceneTargets[2]);

    glBindRenderbuffer(GL_RENDERBUFFER, 0);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
}

void Window::drawScene() {
    glBindFramebuffer(GL_FRAMEBUFFER, sceneBuffers[0]);
    glViewport(0, 0, windowWidth, windowHeight);
    engine -> draw();

    glBindFramebuffer(GL_READ_FRAMEBUFFER, sceneBuffers[0]);
    glBindFramebuffer(GL_DRAW_FRAMEBUFFER, sceneBuffers[1]);
    glBlitFramebuffer(0, 0, windowWidth, windowHeight, 0, 0, windowWidth, windowHeight, GL_COLOR_BUFFER_BIT, GL_NEAREST);

    glBindFramebuffer(GL_READ_FRAMEBUFFER, sceneBuffers[1]);
    glBindFramebuffer(GL_DRAW_FRAMEBUFFER, 0);
    glBlitFramebuffer(0, 0, windowWidth, windowHeight, 0, 0, screenWidth, screenHeight, GL_COLOR_BUFFER_BIT, GL_LINEAR);

    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glViewport(0, 0, screenWidth, screenHeight);
}

Vector2<f32> Window::getScreenScale() const {
    return Vector2<f32>((f32)screenWidth / windowWidth, (f32)screenHeight / windowHeight);
}

void Window::Init() {
    loadResolutions();

    glfwSetTime(0);

 	srand(time(NULL));

	// The multisampling is in the buffer of the scene
	glfwWindowHint(GLFW_SAMPLES, 0);
	glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
	glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
	glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE); // To make MacOS happy; should not be needed
	glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    // In full screen, the mode of the monitor is not changed: the scene is scaled to it
    const GLFWvidmode *mode = glfwGetVideoMode(glfwGetPrimaryMonitor());
    glfwWindowHint(GLFW_REFRESH_RATE, mode->refreshRate);

    // In a window, its size is the one of the options. In full screen it has to be resizable, or
    // GNOME shows it in a window
    glfwWindowHint(GLFW_RESIZABLE, windowed ? GL_FALSE : GL_TRUE);

    // It is always created as a window, and hidden until it is in full screen. If it was created
    // in full screen, GNOME would maximize it when it is changed to a window
    glfwWindowHint(GLFW_VISIBLE, windowed ? GL_TRUE : GL_FALSE);
    const Resolution &size = windowed ? resolutions[currentResolution] : resolutions[0];

    // Create an application window with the following settings:
    window = glfwCreateWindow(size.width, size.height, "Thriving Colony", nullptr, nullptr);
    if (window == nullptr) {
        std::cerr << "Error al crear una ventana de GLFW" << std::endl;
        glfwTerminate();
        exit(0);
    }

    if (windowed) {
        i32 x, y;
        getWindowPosition(x, y);
        glfwSetWindowPos(window, x, y);
    } else {
        glfwSetWindowMonitor(window, glfwGetPrimaryMonitor(), 0, 0, mode->width, mode->height, mode->refreshRate);
        glfwShowWindow(window);
    }

    std::cout << "Info: estas usando la version de OpenGL " <<  glfwGetWindowAttrib(window, GLFW_CONTEXT_VERSION_MAJOR) << "." << glfwGetWindowAttrib(window, GLFW_CONTEXT_VERSION_MINOR) << std::endl;

    glfwMakeContextCurrent(window);
    keepCompositor(window);

    glfwGetFramebufferSize(window, &screenWidth, &screenHeight);
    setSize(screenWidth, screenHeight);
    createSceneBuffer();

    engine = new OBDEngine();
	engine -> Init(windowWidth, windowHeight);
	engine -> createShaderProgram("defaultProgram", "media/shaders/vertexShader.glsl", "media/shaders/fragmentShader.glsl");
	engine -> setCurrentShaderProgram("defaultProgram");
   
	//Gen VAO
	glGenVertexArrays(1, &VAO);

    // create gui manager    
    gui = new ScaledScreen();
    gui -> initialize(window, true);
    // Wait for the monitor before showing each frame, whatever the default of the driver is
    glfwSwapInterval(1);
    scaleGUI();
    UI::Instance() -> Init(screenWidth, screenHeight);

    glfwSetWindowUserPointer(window, gui);

    glfwSetCharCallback(window,
        [](GLFWwindow *w, u32 codepoint) {
            Window::Instance() -> getGUIEnvironment() -> charCallbackEvent(codepoint);
            UI::Instance() -> charEvent(codepoint);
        }
    );

    glfwSetFramebufferSizeCallback(window,
        [](GLFWwindow *w, i32 width, i32 height) {
            Window::Instance() -> resize(width, height);
        }
    );

    dtThen = glfwGetTime();

    skyboxLayer = engine -> createShaderedSceneNode(engine->getDefaultLayer(), "skyboxShader", "media/shaders/vertexShaderSkybox.glsl", "media/shaders/fragmentShaderSkybox.glsl");
	skyboxProgram = engine -> getRegisteredShaderProgram("skyboxShader");

    billboardLayer = engine -> createShaderedSceneNode("billboardShader", "media/shaders/vertexShaderBillboards.glsl", "media/shaders/fragmentShaderBillboards.glsl");
	billboardProgram = engine -> getRegisteredShaderProgram("billboardShader");

#ifdef USEVIDEO
	engine -> InitVideoSystem();
#endif
    imageLayer = engine -> createShaderedSceneNode("imageShader", "media/shaders/vertexShaderImageVideo.glsl", "media/shaders/fragmentShaderImageVideo.glsl");
	imageProgram = engine -> getRegisteredShaderProgram("imageShader");
}

void Window::setGUI() { 
    gui -> setVisible(true);
    gui -> performLayout();
}

void Window::beginScene() {
    f64 now = glfwGetTime();
    lastDeltaTime = deltaTime;
    deltaTime = (f64)(now - dtThen); // Time in seconds
    dtThen = now;
}

void Window::endScene() {
	drawScene();
	glBindVertexArray(VAO);
    gui -> drawWidgets();
    UI::Instance() -> Render();
	glBindVertexArray(0);
    glEnable(GL_DEPTH_TEST);
	glfwSwapBuffers(window);

    // Once per second, in case it has been lost
    if (glfwGetTime() - lastKeepCompositor >= 1) {
        keepCompositor(window);
        lastKeepCompositor = glfwGetTime();
    }

    glfwPollEvents();
}

void Window::close() {
    closeWindow = true;
}

bool Window::isOpen() {
    return (!glfwWindowShouldClose(window) && !closeWindow);
}

void Window::onClose() {
    // It needs the window to free what it has in OpenGL
    UI::Instance() -> CleanUp();
    glfwTerminate();
}

OBDEngine *Window::getEngine() {
	return engine;
}

void Window::setResizeCallback(std::function<void(i32, i32)> f) {
	resizeCallback = f;
}

void Window::triggerResizeCallback(i32 width, i32 height) {
	if (resizeCallback) resizeCallback(width, height);
}

nanogui::Screen* Window::getGUIEnvironment() {
    return gui;
}

i32 Window::getWindowWidth() {
    return windowWidth;
}

i32 Window::getWindowHeight() {
    return windowHeight;
}

f32 Window::getDeltaTime() const{
    return deltaTime;
}

f32 Window::getLastDeltaTime() const{
    return lastDeltaTime;
}

f32 Window::getDeltaTimeVariance() const{
    return deltaTime / 0.016f;
}

void Window::calculateFramerate() {
    framerate = floor(1.0 / deltaTime);
}

i32 Window::getFrameRate() {
    return framerate;
}

ResourceManager *Window::getEngineResourceManager(){
	return engine->getResourceManager();
}

OBDShaderProgram* Window::getSkyboxProgram(){
	return skyboxProgram;
}

OBDSceneNode* Window::getSkyboxLayer(){
	return skyboxLayer;
}

OBDShaderProgram* Window::getBillboardProgram() {
    return billboardProgram;
}

OBDSceneNode* Window::getBillboardLayer() {
    return billboardLayer;
}

OBDShaderProgram* Window::getImageProgram(){
	return imageProgram;
}

OBDSceneNode* Window::getImageLayer(){
	return imageLayer;
}