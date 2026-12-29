#ifndef WINDOW_H
#define WINDOW_H

#include <OBDEngine/OBDEngine.h>
#include <GLFW/glfw3.h>
#include <nanogui/nanogui.h>

#include <Types.h>
#include <MathEngine/Vector2.h>

struct Resolution {
    std::string name;
    i32 width;
    i32 height;
};

class Window {
    public:
        static Window* Instance();

        /**
         * @brief Create the window, in full screen unless the player chose otherwise, with the supported resolution that is closest
         * to the one of the monitor, or the one that the player chose last time.
         */
		void Init();

        /**
         * @brief Get the resolutions of the game that are not bigger than the one of the monitor. If
         * there are not any, the only one is the one of the monitor.
         *
         * @return const std::vector<Resolution>&
         */
        const std::vector<Resolution>& getResolutions() const;

        /**
         * @brief Get the resolution in use.
         *
         * @return i32 position in getResolutions().
         */
        i32 getCurrentResolution() const;

        /**
         * @brief Change the resolution of the game and remember it for the next time.
         *
         * @param i32 position in getResolutions(). In a window, if it does not fit in the desktop,
         * the biggest one that does is used.
         * @param bool true to show the game in a window, false for full screen.
         */
        void setResolution(i32, bool);

        /**
         * @brief Know if the game is in a window, instead of in full screen.
         */
        bool isWindowed() const;

        /**
         * @brief Know if the window of the game is the active one.
         */
        bool isFocused() const;

        void handleGUIEvents();

        void setGUI();

        void beginScene();
        void endScene();

        void close();

        bool isOpen();
        
        void onClose();

		OBDEngine *getEngine();

		void setResizeCallback(std::function<void(i32, i32)>);

		void triggerResizeCallback(i32, i32);
		
        nanogui::Screen* getGUIEnvironment();

        i32 getWindowWidth();
        i32 getWindowHeight();

        f32 getDeltaTime() const;
        f32 getLastDeltaTime() const;
        f32 getDeltaTimeVariance() const;
        
        GLFWwindow *getWindow() {
            return window;
        }

		/**
		 * @brief Get the Engine Resource Manager object
		 * 
		 * @return ResourceManager* 
		 */
		ResourceManager *getEngineResourceManager();

        /**
         * @brief calculates the framerate of the window. It is important to call
         * this function after the game logic has fully executed to see how long it
         * took to get through it, otherwise results won't be correct.
         * 
         */
        void calculateFramerate();

        /**
         * @brief returns the current framerate
         * 
         * @return i32 framerate
         */
        i32 getFrameRate();

        /**
         * @brief Get the program where are going to be created all Skybox.
         * 
         * @return OBDShaderProgram* that is going to be the value of SkyboxLayer.
         */
        OBDShaderProgram* getSkyboxProgram();

        /**
         * @brief Get the layer where are going to be created all Skybox.
         * 
         * @return OBDSceneNode* that is going to be the value of SkyboxLayer.
         */
        OBDSceneNode* getSkyboxLayer();

        /**
         * @brief Get the program where are going to be created all billboards.
         * 
         * @return OBDShaderProgram* that is going to be the value of billboardLayer.
         */
        OBDShaderProgram* getBillboardProgram();

        /**
         * @brief Get the layer where are going to be created all billboards.
         * 
         * @return OBDSceneNode* that is going to be the value of billboardLayer.
         */
        OBDSceneNode* getBillboardLayer();

        /**
         * @brief Get the program where are going to be created all image.
         * 
         * @return OBDShaderProgram* that is going to be the value of imageLayer.
         */
        OBDShaderProgram* getImageProgram();

        /**
         * @brief Get the layer where are going to be created all image.
         * 
         * @return OBDSceneNode* that is going to be the value of imageLayer.
         */
        OBDSceneNode* getImageLayer();
        
        /**
         * @brief Get how many pixels of the window are in each one of the game. In full screen the
         * mode of the monitor does not change, but the scene is drawn with the chosen resolution.
         */
        Vector2<f32> getScreenScale() const;

        // Size with which the scene is drawn, that is also the one of the coordinates of the mouse
        i32 windowWidth;
        i32 windowHeight;
		Vector2<i32> screenCenter;
    protected:
        Window();
        virtual ~Window();
        Window(const Window & );
        Window &operator = (const Window & );
    private:
        void setGLAttributes();

        // Fill the list of resolutions and choose the saved one or the closest one to the monitor
        void loadResolutions();
        // The biggest resolution, up to the given one, whose window fits in the desktop
        i32 fitInDesktop(i32) const;
        // Where the window has to be to be centered in the desktop
        void getWindowPosition(i32 &, i32 &) const;
        // Calculate the size of the scene for a size of the window
        void setSize(i32, i32);
        // Create the image where the scene is drawn, before being scaled to the window
        void createSceneBuffer();
        void drawScene();
        // Adapt everything to the size of the window
        void resize(i32, i32);
        // The interface is designed for 1280x720: scale it to the size of the window
        void scaleGUI();

        std::vector<Resolution> resolutions;
        i32 currentResolution;
        bool windowed;
        f64 lastKeepCompositor;

        // Real size of the window
        i32 screenWidth;
        i32 screenHeight;
        // With and without multisampling
        GLuint sceneBuffers[2];
        // Color and depth of the first one, and color of the second one
        GLuint sceneTargets[3];

        static Window* pinstance;

        GLFWwindow* window;

        bool closeWindow;

		OBDEngine *engine;

        //Layer where are going to be created all skybox;
		OBDShaderProgram *skyboxProgram;
        OBDSceneNode* skyboxLayer;

        //Layer where are going to be created all billboards;
		OBDShaderProgram *billboardProgram;
        OBDSceneNode* billboardLayer;

        //Layer where are going to be created all image;
		OBDShaderProgram *imageProgram;
        OBDSceneNode* imageLayer;
		
		GLuint VAO;
        nanogui::Screen* gui;
        
        f64 dtThen;
        f64 deltaTime;
        f64 lastDeltaTime;
        i32 framerate;

		std::function<void(i32, i32)> resizeCallback;
};

#endif