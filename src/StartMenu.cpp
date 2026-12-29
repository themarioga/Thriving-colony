#include "StartMenu.h"
#include "Language.h"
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

    buttonStart = createButton(bgMain, "", buttonSize, 28);
    buttonOptions = createButton(bgMain, "", buttonSize, 28);
    buttonQuit = createButton(bgMain, "", buttonSize, 28);

    //Options
    languages = getLanguages();

    for (const Resolution &r : Window::Instance()->getResolutions()) {
        resolution . push_back(r.name + " (" + std::to_string(r.width) + "x" + std::to_string(r.height) + ")");
    }

    bgOptions = new Panel("");
    bgOptions -> setTransparent();
    screenModes = {"Full screen", "Window"};

    bgOptions -> setVerticalLayout(5);

    optionsP = createLabel(bgOptions, "", 28);
    languageP = createLabel(bgOptions, "", 18);
    languageCb = createComboBox(bgOptions, languages, comboSize);
    languageCb -> setSelectedOption(getLanguage());
    resolutionP = createLabel(bgOptions, "", 18);
    resolutionCb = createComboBox(bgOptions, resolution, comboSize);
    resolutionCb -> setSelectedOption(Window::Instance()->getCurrentResolution());
    screenModeP = createLabel(bgOptions, "", 18);
    screenModeCb = createComboBox(bgOptions, screenModes, comboSize);
    screenModeCb -> setSelectedOption(Window::Instance()->isWindowed() ? 1 : 0);
    buttonAccept = createButton(bgOptions, "", smallButtonSize, 20);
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

    playP = createLabel(bgPlay, "", 28);
    racesP = createLabel(bgPlay, "", 18);
    racesCb = createComboBox(bgPlay, races, comboSize);
    mapsP = createLabel(bgPlay, "", 18);
    mapsCb = createComboBox(bgPlay, maps, comboSize);
    buttonPlay = createButton(bgPlay, "", smallButtonSize, 20);
    buttonBack = createButton(bgPlay, "", smallButtonSize, 20);
    bgPlay -> hide();

    setTexts();
    centerMenus();
    Window::Instance() -> setResizeCallback([this](i32, i32) { centerMenus(); });

    Window::Instance() -> setGUI();

	Game::Instance() -> getGameState() -> getMap() -> setMap(map_paths[mapsCb->getSelectedOption()]);
	if (races[racesCb->getSelectedOption()] == "Drorania") Game::Instance() -> getGameState() -> getMap() -> setBreeds("Drorania", "Kaonov");
	else if (races[racesCb->getSelectedOption()] == "Kaonov") Game::Instance() -> getGameState() -> getMap() -> setBreeds("Kaonov", "Drorania");
}

void StartMenu::setTexts() {
    buttonStart -> setText(tr("Play"));
    buttonOptions -> setText(tr("Options"));
    buttonQuit -> setText(tr("Quit"));
    optionsP -> setLabel(tr("Options"));
    languageP -> setLabel(tr("Choose a language"));
    resolutionP -> setLabel(tr("Choose a screen resolution"));
    screenModeP -> setLabel(tr("Choose a screen mode"));
    buttonAccept -> setText(tr("Accept changes"));
    playP -> setLabel(tr("Game options"));
    racesP -> setLabel(tr("Select a race"));
    mapsP -> setLabel(tr("Select a map"));
    buttonPlay -> setText(tr("Start match"));
    buttonBack -> setText(tr("Main menu"));

    std::vector<std::string> modes;
    for (const std::string &m : screenModes) modes . push_back(tr(m));
    screenModeCb -> setOptions(modes);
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
    screenModes . clear();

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
    delete screenModeP;
    delete screenModeCb;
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
        setLanguage(languageCb->getSelectedOption());
        setTexts();
        centerMenus();
        Window::Instance() -> setResolution(resolutionCb->getSelectedOption(), screenModeCb->getSelectedOption() == 1);
        // It can be a smaller one, if the window did not fit
        resolutionCb -> setSelectedOption(Window::Instance()->getCurrentResolution());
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