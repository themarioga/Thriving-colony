#include "StartMenu.h"
#include "Game.h"
#include <SoundEngine/SoundSystem.h>

static Button *createButton(GUIElement *parent, std::string text, Vector2<i32> size, i32 fontSize) {
    Button *b = new Button(parent, text);
    b -> setSize(size);
    b -> setFontSize(fontSize);
    return b;
}

static Label *createLabel(GUIElement *parent, std::string text, i32 fontSize) {
    Label *l = new Label(parent, text);
    l -> setFontSize(fontSize);
    return l;
}

static ComboBox *createComboBox(GUIElement *parent, const std::vector<std::string> &options, Vector2<i32> size) {
    ComboBox *c = new ComboBox(parent, options);
    c -> setFixedSize(size);
    c -> setFontSize(20);
    return c;
}

// The background video has a frame, whose hole is not in the center of the screen
static void centerInFrame(GUIElement *element) {
    nanogui::Screen *gui = Window::Instance() -> getGUIEnvironment();
    gui -> performLayout();

    const Eigen::Vector2i size = element -> getGUIElement() -> size();
    element -> setPosition(Vector2<i32>(gui -> width() * 0.499f - size.x() / 2, gui -> height() * 0.584f - size.y() / 2));
}

StartMenu::StartMenu() {
#ifdef USEVIDEO
	video = new Video("media/videos/Pantalla_menu.mp4");
	video -> play();
	video -> setLoop(true);
#endif
    ResourceJSON *r = (ResourceJSON*)IO::Instance() -> getResourceManager() -> getResource("media/maps/maplist.json", true);
    json j = *r -> getJSON();

    const Vector2<i32> buttonSize(260, 56), smallButtonSize(260, 42), comboSize(260, 40);

    //Main
    bgMain = new Widget();
    bgMain -> setVerticalLayout(24);

    buttonStart = createButton(bgMain, "Play", buttonSize, 28);
    buttonOptions = createButton(bgMain, "Options", buttonSize, 28);
    buttonQuit = createButton(bgMain, "Quit", buttonSize, 28);

    //Options
    languages . push_back("English");
    languages . push_back("Spanish");

    for (const Resolution &r : Window::Instance()->getResolutions()) {
        resolution . push_back(r.name + " (" + std::to_string(r.width) + "x" + std::to_string(r.height) + ")");
    }

    bgOptions = new Panel("");
    bgOptions -> setTransparent();
    bgOptions -> setVerticalLayout(9);

    optionsP = createLabel(bgOptions, "Options", 28);
    languageP = createLabel(bgOptions, "Choose a language", 18);
    languageCb = createComboBox(bgOptions, languages, comboSize);
    resolutionP = createLabel(bgOptions, "Choose a screen resolution", 18);
    resolutionCb = createComboBox(bgOptions, resolution, comboSize);
    resolutionCb -> setSelectedOption(Window::Instance()->getCurrentResolution());
    buttonAccept = createButton(bgOptions, "Accept changes", smallButtonSize, 20);
    bgOptions -> hide();

    //Play
    races . push_back("Drorania");
    races . push_back("Kaonov");

    for (auto& element : j["list"]) {
    	maps . push_back(element["name"].get<std::string>());
    	map_paths . push_back(element["map"].get<std::string>());
	}

    bgPlay = new Panel("");
    bgPlay -> setTransparent();
    bgPlay -> setVerticalLayout(7);

    playP = createLabel(bgPlay, "Game options", 28);
    racesP = createLabel(bgPlay, "Select a race", 18);
    racesCb = createComboBox(bgPlay, races, comboSize);
    mapsP = createLabel(bgPlay, "Select a map", 18);
    mapsCb = createComboBox(bgPlay, maps, comboSize);
    buttonPlay = createButton(bgPlay, "Start match", smallButtonSize, 20);
    buttonBack = createButton(bgPlay, "Main menu", smallButtonSize, 20);
    bgPlay -> hide();

    centerMenus();
    Window::Instance() -> setResizeCallback([this](i32, i32) { centerMenus(); });

    Window::Instance() -> setGUI();

	Game::Instance() -> getGameState() -> getMap() -> setMap(map_paths[mapsCb->getSelectedOption()]);
	if (races[racesCb->getSelectedOption()] == "Drorania") Game::Instance() -> getGameState() -> getMap() -> setBreeds("Drorania", "Kaonov");
	else if (races[racesCb->getSelectedOption()] == "Kaonov") Game::Instance() -> getGameState() -> getMap() -> setBreeds("Kaonov", "Drorania");
}

void StartMenu::centerMenus() {
    centerInFrame(bgMain);
    centerInFrame(bgOptions);
    centerInFrame(bgPlay);
}

StartMenu::~StartMenu() {
    Window::Instance() -> setResizeCallback(nullptr);

    races . clear();
    maps . clear();
    languages . clear();
    resolution . clear();

    delete buttonQuit;
    delete buttonStart;
    delete buttonOptions;
    delete bgMain;

    delete bgOptions;
    delete optionsP;
    delete languageP;
    delete languageCb,
    delete resolutionP;
    delete resolutionCb;
    delete buttonAccept;

    delete bgPlay;
    delete playP;
    delete racesP;
    delete racesCb;
    delete mapsP;
    delete mapsCb;
    delete buttonPlay;
    delete buttonBack;
#ifdef USEVIDEO
	delete video;
#endif
}

void StartMenu::setHUDEvents() {
    buttonQuit -> setCallback([]{
        SoundSystem::Instance() -> playSFXEvent("MenuClick");
        Window::Instance() -> close();
    });

    buttonStart -> setCallback([this]{
        SoundSystem::Instance() -> playSFXEvent("MenuClick");
        bgMain -> hide();
        bgPlay -> show();
    });

    buttonOptions -> setCallback([this]{
        SoundSystem::Instance() -> playSFXEvent("MenuClick");
        bgMain -> hide();
        bgOptions -> show();
    });

    buttonAccept -> setCallback([this]{
        SoundSystem::Instance() -> playSFXEvent("MenuClick");
        bgOptions -> hide();
        bgMain -> show();
        Window::Instance() -> setResolution(resolutionCb->getSelectedOption());
    });

	mapsCb -> setCallback([this] (bool a) {
        SoundSystem::Instance() -> playSFXEvent("MenuClick");
		Game::Instance() -> getGameState() -> getMap() -> setMap(map_paths[mapsCb->getSelectedOption()]);
    });

	racesCb -> setCallback([this] (bool a) {
        SoundSystem::Instance() -> playSFXEvent("MenuClick");
		if (races[racesCb->getSelectedOption()] == "Drorania") Game::Instance() -> getGameState() -> getMap() -> setBreeds("Drorania", "Kaonov");
		else if (races[racesCb->getSelectedOption()] == "Kaonov") Game::Instance() -> getGameState() -> getMap() -> setBreeds("Kaonov", "Drorania");
    });

    buttonPlay -> setCallback([]{
        SoundSystem::Instance() -> playSFXEvent("MenuClick");
        Game::Instance() -> changeState(Enumeration::State::GameState);
    });

    buttonBack -> setCallback([this]{
        SoundSystem::Instance() -> playSFXEvent("MenuClick");
        bgMain -> show();
        bgPlay -> hide();
    });

}