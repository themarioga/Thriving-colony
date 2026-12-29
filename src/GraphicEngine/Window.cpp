#include "Window.h"
#include "Compositor.h"
#include <cstdlib>
#include <fstream>
#include <sys/stat.h>

// Resolutions of the game
static const Resolution RESOLUTIONS[] = {
    {"HD Ready", 1280, 720},
    {"Full HD", 1920, 1080},
    {"2K", 2560, 1440},
    {"4K", 3840, 2160}
};

// File with the resolution that the player chose, as 1920x1080. It is outside of the project, in the
// folder for the settings of the user. Empty if there is not any
static std::string getSettingsPath(bool create) {
    std::string path;
    const char *config = std::getenv("XDG_CONFIG_HOME");
    const char *home = std::getenv("HOME");
    if (config != nullptr && config[0] == '/') path = config;
    else if (home != nullptr && home[0] == '/') path = std::string(home) + "/.config";
    else return "";

    if (create) mkdir(path.c_str(), 0700);
    path += "/thriving-colony";
    if (create) mkdir(path.c_str(), 0755);
    return path + "/resolution";
}

static bool loadResolution(i32 &width, i32 &height) {
    std::ifstream file(getSettingsPath(false));
    char x = 0;
    return (file >> width >> x >> height) && x == 'x';
}

static void saveResolution(const Resolution &r) {
    std::ofstream file(getSettingsPath(true));
    file << r.width << "x" << r.height << std::endl;
    if (!file) std::cerr << "Aviso: no se ha podido guardar la resolucion" << std::endl;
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
    lastKeepCompositor = 0;
    
    if (!glfwInit()) {
		std::cerr << "Error al inicializar GLFW" << std::endl;
		exit(0);
	}

    // Init last delta time
    lastDeltaTime = 0.014;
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

    i32 count = 0;
    const GLFWvidmode *modes = glfwGetVideoModes(monitor, &count);

    resolutions.clear();
    for (const Resolution &r : RESOLUTIONS) {
        for (i32 i = 0; i < count; i++) {
            if (modes[i].width == r.width && modes[i].height == r.height) {
                resolutions.push_back(r);
                break;
            }
        }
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
    if (!loadResolution(width, height)) return;
    for (std::size_t i = 0; i < resolutions.size(); i++) {
        if (resolutions[i].width == width && resolutions[i].height == height) currentResolution = i;
    }
}

const std::vector<Resolution>& Window::getResolutions() const {
    return resolutions;
}

i32 Window::getCurrentResolution() const {
    return currentResolution;
}

void Window::setResolution(i32 r) {
    if (r < 0 || r >= (i32)resolutions.size() || r == currentResolution) return;
    currentResolution = r;

    // The size of everything else changes in the callback of the framebuffer
    GLFWmonitor *monitor = glfwGetPrimaryMonitor();
    glfwSetWindowMonitor(window, monitor, 0, 0, resolutions[r].width, resolutions[r].height, glfwGetVideoMode(monitor)->refreshRate);
    keepCompositor(window);
    saveResolution(resolutions[r]);
}

void Window::scaleGUI() {
    static_cast<ScaledScreen*>(gui) -> setScale(std::min(windowWidth / 1280.0f, windowHeight / 720.0f));
    gui -> resizeCallbackEvent(windowWidth, windowHeight);
}

void Window::resize(i32 width, i32 height) {
    // It has no size while it is minimized
    if (width <= 0 || height <= 0) return;

    windowWidth = width;
    windowHeight = height;
    screenCenter.set(width/2, height/2);

    engine -> setWindowSize(width, height);
    scaleGUI();
    triggerResizeCallback(width, height);
}

void Window::Init() {
    loadResolutions();

    windowWidth = resolutions[currentResolution].width;
    windowHeight = resolutions[currentResolution].height;
    screenCenter = Vector2<i32>(windowWidth/2, windowHeight/2);

    glfwSetTime(0);

 	srand(time(NULL));

	glfwWindowHint(GLFW_SAMPLES, 4);
	glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
	glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
	glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE); // To make MacOS happy; should not be needed
	glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    // Otherwise GLFW chooses the highest one, which also changes the mode of the monitor
    glfwWindowHint(GLFW_REFRESH_RATE, glfwGetVideoMode(glfwGetPrimaryMonitor())->refreshRate);

    // Create an application window with the following settings:
    window = glfwCreateWindow(windowWidth, windowHeight, "Thriving Colony", glfwGetPrimaryMonitor(), nullptr);
    if (window == nullptr) {
        std::cerr << "Error al crear una ventana de GLFW" << std::endl;
        glfwTerminate();
        exit(0);
    }

    std::cout << "Info: estas usando la version de OpenGL " <<  glfwGetWindowAttrib(window, GLFW_CONTEXT_VERSION_MAJOR) << "." << glfwGetWindowAttrib(window, GLFW_CONTEXT_VERSION_MINOR) << std::endl;

    glfwMakeContextCurrent(window);
    keepCompositor(window);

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

    glfwSetWindowUserPointer(window, gui);

    glfwSetCharCallback(window,
        [](GLFWwindow *w, u32 codepoint) {
            Window::Instance() -> getGUIEnvironment() -> charCallbackEvent(codepoint);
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
	engine->draw();
	glBindVertexArray(VAO);
    gui -> drawWidgets();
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