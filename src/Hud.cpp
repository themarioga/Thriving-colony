#include "Hud.h"
#include "Language.h"

#include "Human.h"
#include "Map.h"
#include "IA.h"
#include "IOEngine/IO.h"
#include "GraphicEngine/Window.h"

#define _WIDTH 100
#define _HEIGHT 30

// The costs and the effects come from the same data as the rules, so that they always agree
static std::string costText(i32 metal, i32 crystal) {
    std::string text = "\n" + tr("Metal cost") + ": " + std::to_string(metal);
    if (crystal > 0) text += "\n" + tr("Crystal cost") + ": " + std::to_string(crystal);
    return text;
}

static std::string buildingTooltip(std::string type, std::string description) {
    const BuildingData &data = Human::Instance() -> getBuildingManager() -> getBuildingData(type);
    std::string text = description + costText(data.metalCost, data.crystalCost);
    if (data.citizensVariation > 0) text += "\n" + tr("Denizens") + " +" + std::to_string(data.citizensVariation);
    if (data.happinessVariation > 0) text += "\n" + tr("Happiness") + " +" + std::to_string(data.happinessVariation);
    if (type == "Siderurgy") text += "\n" + tr("Metal/second") + " +" + std::to_string(Map::Instance() -> getMetalProductivity());
    if (type == "Quarry") text += "\n" + tr("Crystal/second") + " +" + std::to_string(Map::Instance() -> getCrystalProductivity());
    return text;
}

static std::string unitTooltip(std::string type, std::string description) {
    const UnitData &data = Human::Instance() -> getUnitManager() -> getUnitData(type);
    return description + costText(data.metalCost, data.crystalCost);
}

Hud* Hud::pinstance = 0;

Hud* Hud::Instance() {
    if (pinstance == 0) {
        pinstance = new Hud();
    }
    return pinstance;
}

Hud::Hud() {
    popUpOpen = false;

    screen = nullptr;
    loadingScreen = nullptr;
    playerTimer = nullptr;
}

Hud::~Hud() {
    //Al cleanUp
}

void Hud::Init() {
    toastTimer = new Timer(2, true);
    toastTimer -> setCallback([&]() {
		if (notificationQueue.size()) {
			showToast(notificationQueue.front());
			notificationQueue.pop();
		} else hideToast();
    });
	
    // Building buttons panel
    buildingsPanel = new Panel(tr("Buildings"));

    buildingsPanel -> setPosition(Vector2<i32>(125, 445));

    // General
    generalWidget = new Widget(buildingsPanel);
    generalWidget -> setVerticalLayout();

    new Label(generalWidget, tr("General functions"));

    buttonExpandTerrain = new Button(generalWidget, tr("Expand terrain"));
    buttonExpandTerrain -> setSize(Vector2<i32>(_WIDTH, _HEIGHT));
    buttonExpandTerrain -> setBackgroundColor(150, 0, 200, 200);

    buttonOpenPanel = new Button(generalWidget, tr("Open Panel"));
    buttonOpenPanel -> setSize(Vector2<i32>(_WIDTH, _HEIGHT));
    buttonOpenPanel -> setBackgroundColor(150, 0, 200, 200);

    // Resources
    resourceWidget = new Widget(buildingsPanel);
    resourceWidget -> setVerticalLayout();
    resourceWidget -> setPosition(Vector2<i32>(20, 640));
    
    new Label(resourceWidget, tr("Resource buildings"));
    buttonHouse = new Button(resourceWidget, tr("Home"));
    buttonHouse -> setSize(Vector2<i32>(_WIDTH, _HEIGHT));
    buttonHouse -> setBackgroundColor(150, 0, 200, 0);

    buttonSiderurgy = new Button(resourceWidget, tr("Siderurgy"));
    buttonSiderurgy -> setSize(Vector2<i32>(_WIDTH, _HEIGHT));
    buttonSiderurgy -> setBackgroundColor(150, 0, 200 ,0);

    buttonQuarry = new Button(resourceWidget, tr("Crystal quarry"));
    buttonQuarry -> setSize(Vector2<i32>(_WIDTH, _HEIGHT));
    buttonQuarry -> setBackgroundColor(150, 0, 200, 0);

    // Services
    serviceWidget = new Widget(buildingsPanel);
    serviceWidget -> setVerticalLayout();
    serviceWidget -> setPosition(Vector2<i32>(20, 640));

    new Label(serviceWidget, tr("Service buildings"));
    buttonSchool = new Button(serviceWidget, tr("Research lab"));
    buttonSchool -> setSize(Vector2<i32>(_WIDTH, _HEIGHT));
    buttonSchool -> setBackgroundColor(150, 200, 0, 200);

    buttonMarket = new Button(serviceWidget, tr("Resource center"));
    buttonMarket -> setSize(Vector2<i32>(_WIDTH, _HEIGHT));
    buttonMarket -> setBackgroundColor(150, 200, 0, 200);

    buttonHospital = new Button(serviceWidget, tr("Healing center"));
    buttonHospital -> setSize(Vector2<i32>(_WIDTH, _HEIGHT));
    buttonHospital -> setBackgroundColor(150, 200, 0, 200);

    // Military
    militaryWidget = new Widget(buildingsPanel);
    militaryWidget -> setVerticalLayout();
    militaryWidget -> setPosition(Vector2<i32>(20, 640));

    new Label(militaryWidget, tr("Military buildings"));
    buttonBarrack = new Button(militaryWidget, tr("Infantry center"));
    buttonBarrack -> setSize(Vector2<i32>(_WIDTH, _HEIGHT));
    buttonBarrack -> setBackgroundColor(150, 200, 0, 0);

    buttonBarn = new Button(militaryWidget, tr("Creature lab"));
    buttonBarn -> setSize(Vector2<i32>(_WIDTH, _HEIGHT));
    buttonBarn -> setBackgroundColor(150, 200, 0, 0);

    buttonWorkshop = new Button(militaryWidget, tr("War factory"));
    buttonWorkshop -> setSize(Vector2<i32>(_WIDTH, _HEIGHT));
    buttonWorkshop -> setBackgroundColor(150, 200, 0, 0);

    // Defense
    defenseWidget = new Widget(buildingsPanel);
    defenseWidget -> setVerticalLayout();
    defenseWidget -> setPosition(Vector2<i32>(20, 640));

    new Label(defenseWidget, tr("Defensive buildings"));
    buttonTower = new Button(defenseWidget, tr("Watchtower"));
    buttonTower -> setSize(Vector2<i32>(_WIDTH, _HEIGHT));
    buttonTower -> setBackgroundColor(150, 0, 0, 200);

    buttonWall = new Button(defenseWidget, tr("Wall"));
    buttonWall -> setSize(Vector2<i32>(_WIDTH, _HEIGHT));
    buttonWall -> setBackgroundColor(150, 0, 0, 200);

    // Button callbacks
    buttonBarn->setTooltip(buildingTooltip("Barn", tr("Build a barn that will allow you to train mounted military units.")));
    buttonBarn->setCallback([]{
        Human::Instance() -> getBuildingManager() -> setBuildingMode("Barn");
    });

    buttonBarrack->setTooltip(buildingTooltip("Barrack", tr("Build a barrack that will allow you to train basic military units.")));
    buttonBarrack->setCallback([]{
        Human::Instance() -> getBuildingManager() -> setBuildingMode("Barrack");
    });

    buttonHouse->setTooltip(buildingTooltip("House", tr("Build a home that will increase your total citizens.")));
    buttonHouse->setCallback([]{
        Human::Instance() -> getBuildingManager() -> setBuildingMode("House");
    });

    buttonHospital->setTooltip(buildingTooltip("Hospital", tr("Build a hospital that will improve your citizens happiness.")));
    buttonHospital->setCallback([]{
        Human::Instance() -> getBuildingManager() -> setBuildingMode("Hospital");
    });

    buttonMarket->setTooltip(buildingTooltip("Market", tr("Build a market that will improve your citizens happiness.")));
    buttonMarket->setCallback([]{
        Human::Instance() -> getBuildingManager() -> setBuildingMode("Market");
    });

    buttonQuarry->setTooltip(buildingTooltip("Quarry", tr("Build a quarry that will produce crystal over time.")));
    buttonQuarry->setCallback([]{
        Human::Instance() -> getBuildingManager() -> setBuildingMode("Quarry");
    });

    buttonSchool->setTooltip(buildingTooltip("School", tr("Build a school that will improve your citizens happiness.")));
    buttonSchool->setCallback([]{
        Human::Instance() -> getBuildingManager() -> setBuildingMode("School");
    });

    buttonSiderurgy->setTooltip(buildingTooltip("Siderurgy", tr("Build a siderurgy that will produce metal over time.")));
    buttonSiderurgy->setCallback([]{
        Human::Instance() -> getBuildingManager() -> setBuildingMode("Siderurgy");
    });

    buttonTower->setTooltip(buildingTooltip("Tower", tr("Build a tower that will protect your city from outsiders by attacking them.")));
    buttonTower->setCallback([]{
        Human::Instance() -> getBuildingManager() -> setBuildingMode("Tower");
    });

    buttonWall->setTooltip(buildingTooltip("Wall", tr("Build a wall that will protect your city from outsiders.")));
    buttonWall->setCallback([]{
        Human::Instance() -> getBuildingManager() -> setBuildingMode("Wall");
    });

    buttonWorkshop->setTooltip(buildingTooltip("Workshop", tr("Build a workshop that will allow you to create siege weapons.")));
    buttonWorkshop->setCallback([]{
        Human::Instance() -> getBuildingManager() -> setBuildingMode("Workshop");
    });

    buttonExpandTerrain->setTooltip(tr("Purchase a terrain expansion that will allow you to build a bigger city.") + costText(Player::EXPANSION_COST, 0));
    buttonExpandTerrain->setCallback([&]{
        if (Human::Instance() -> increaseBuildableRange()) {
            addToastToQueue(tr("The terrain has been expanded"));
        }
    });

    buttonOpenPanel->setTooltip(tr("Open your panel to manage your city."));

    buttonOpenPanel->setCallback([&]{
        if (!tabContainer->isVisible()) {
            showPopup();
        } else {
            hidePopup();
        }
    });
    
    tabContainer = new Panel(tr("Building viewer"));
        tabContainer -> setSize(Vector2<i32>(350, 300));
        tabContainer -> setGroupLayout();
        tabs = new TabPanel(tabContainer);
        Tab *mainBuildingTab = tabs->createTab(tr("Main Building"));
        Tab *barrackTab = tabs->createTab(tr("Barrack"));
        Tab *barnTab = tabs->createTab(tr("Barn"));
        Tab *workshopTab = tabs->createTab(tr("Workshop"));

        //MainBuildingTab
        {
            Button *b = new Button(mainBuildingTab, tr("Close"));
            b->setTooltip(tr("Close popup"));
            b->setCallback([&] {
                hidePopup();
            });

            hallTroopList = new ComboBox(mainBuildingTab, {});

            b = new Button(mainBuildingTab, tr("Deploy selected troop"));
            b -> setTooltip(tr("Deploy your selected unit onto the map"));
            b -> setCallback([&]{
                i32 index = hallTroopList -> getSelectedOption();
                if (index >= 0) {
                    i32 id = troopsInHallIDs . at(index);
                    Human::Instance() -> getUnitManager() -> startDeployingTroop(id);
                }
                hidePopup();
            });

            b = new Button(mainBuildingTab, tr("Deploy all troops"));
            b -> setTooltip(tr("Deploy all your units onto the map"));
            b -> setCallback([&]{
                Human::Instance() -> getUnitManager() -> startDeployingAllTroops();
                hidePopup();
            });

            b = new Button(mainBuildingTab, tr("Retract all troops"));
            b -> setTooltip(tr("Retract your units back into your town hall"));
            b -> setCallback([&]{
                IO::Instance() -> getEventManager() -> triggerEvent("RetractTroopsHuman");
            });
        }
        //BarrackTab
        {
            Button *b = new Button(barrackTab, tr("Close"));
            b->setTooltip(tr("Close popup"));
            b->setCallback([&] {
                hidePopup();
            });

            barrackEmpty = new Widget(barrackTab);
            barrackEmpty -> setGroupLayout();
            new Label(barrackEmpty, tr("This building is not active yet"));

            barrackContent = new Widget(barrackTab);
            barrackContent -> setGroupLayout();

            b = new Button(barrackContent, tr("Create melee footman"));
            b -> setTooltip(unitTooltip("StandardM", tr("Create a melee unit that moves around by feet")));
            b->setCallback([&] {
                Human::Instance() -> getUnitManager() -> createTroop("StandardM");
            });
            
            b = new Button(barrackContent, tr("Create ranged footman"));
            b -> setTooltip(unitTooltip("StandardR", tr("Create a ranged unit that moves around by feet")));
            b->setCallback([&] {
                Human::Instance() -> getUnitManager() -> createTroop("StandardR");
            });

            ScrollPanel *barrackScroll = new ScrollPanel(barrackContent);
            barrackScroll -> setSize(Vector2<i32>(250, 50));
            barrackTroopQueueWidget = new Widget(barrackScroll);
            barrackTroopQueueWidget -> setGroupLayout();
        }
        //BarnTab
        {
            Button *b = new Button(barnTab, tr("Close"));
            b->setTooltip(tr("Close popup"));
            b->setCallback([&] {
                hidePopup();
            });

            barnEmpty = new Widget(barnTab);
            barnEmpty -> setGroupLayout();
            new Label(barnEmpty, tr("This building is not active yet"));

            barnContent = new Widget(barnTab);
            barnContent -> setGroupLayout();

            b = new Button(barnContent, tr("Create mounted melee unit"));
            b -> setTooltip(unitTooltip("AdvancedM", tr("Create a melee unit that rides a mighty beast")));
            b->setCallback([&] {
                Human::Instance() -> getUnitManager() -> createTroop("AdvancedM");
            });
            
            b = new Button(barnContent, tr("Create creature"));
            b -> hide();
            b -> setTooltip(unitTooltip("AdvancedR", tr("Create a ranged unit that rides a mighty beast")));
            b->setCallback([&] {
                Human::Instance() -> getUnitManager() -> createTroop("AdvancedR");
            });

            b = new Button(barnContent, tr("Create idol"));
            b -> setTooltip(unitTooltip("Idol", tr("Create a overwhelmingly powerful creature to destroy your enemies")));
            b->setCallback([&] {
                Human::Instance() -> getUnitManager() -> createTroop("Idol");
            });

            ScrollPanel *barnScroll = new ScrollPanel(barnContent);
            barnScroll -> setSize(Vector2<i32>(250, 50));
            barnTroopQueueWidget = new Widget(barnScroll);
            barnTroopQueueWidget -> setVerticalLayout();
        }
        //Workshop tab
        {
            Button *b = new Button(workshopTab, tr("Close"));
            b->setTooltip(tr("Close popup"));
            b->setCallback([&] {
                hidePopup();
            });

            workshopEmpty = new Widget(workshopTab);
            workshopEmpty -> setGroupLayout();
            new Label(workshopEmpty, tr("This building is not active yet"));

            workshopContent = new Widget(workshopTab);
            workshopContent -> setGroupLayout();

            b = new Button(workshopContent, tr("Create ram"));
            b -> setTooltip(unitTooltip("Desintegrator", tr("Create a ram that specializes in destroying buildings")));
            b->setCallback([&] {
                Human::Instance() -> getUnitManager() -> createTroop("Desintegrator");
            });
            
            b = new Button(workshopContent, tr("Create catapult"));
            b -> setTooltip(unitTooltip("Launcher", tr("Create a catapult that heavy area of damage")));
            b->setCallback([&] {
                Human::Instance() -> getUnitManager() -> createTroop("Launcher");
            });

            ScrollPanel *workshopScroll = new ScrollPanel(workshopContent);
            workshopScroll -> setSize(Vector2<i32>(250, 50));
            workshopTroopQueueWidget = new Widget(workshopScroll);
            workshopTroopQueueWidget -> setVerticalLayout();
        }
    tabs->changeActiveTab(0);
    tabContainer->refreshLayout();
    tabContainer->center();

    //Hide tabs
    mainBuildingTab->hide();
    barrackContent -> hide();
    barnContent -> hide();
    workshopContent -> hide();
    tabContainer->hide();

    //Hide building buttons
    buttonHouse -> hide();
    buttonSiderurgy -> hide();
    buttonQuarry -> hide();
    buttonSchool -> hide();
    buttonMarket -> hide();
    buttonHospital -> hide();
    buttonBarrack -> hide();
    buttonBarn -> hide();
    buttonWorkshop -> hide();
    buttonTower -> hide();
    buttonWall -> hide();
    buttonExpandTerrain -> hide();

    //Hide panel widgets
    generalWidget -> hide();
    resourceWidget -> hide();
    serviceWidget -> hide();
    militaryWidget -> hide();
    defenseWidget -> hide();

    // Hide panel
    buildingsPanel -> hide();

    Window::Instance() -> setGUI();
}

void Hud::Update() { 
	
}

void Hud::CleanUp() {
    delete toastTimer;
    delete playerTimer;
    playerTimer = nullptr;
    delete screen;
    screen = nullptr;

    delete buttonExpandTerrain;
    delete buttonOpenPanel;
    delete buttonHouse;
    delete buttonSiderurgy;
    delete buttonQuarry;
    delete resourceWidget;
    delete buttonSchool;
    delete buttonMarket;
    delete buttonHospital;
    delete serviceWidget;
    delete buttonBarrack;
    delete buttonBarn;
    delete buttonWorkshop;
    delete militaryWidget;
    delete buttonTower;
    delete buttonWall;
    delete defenseWidget;
    delete buildingsPanel;
    delete generalWidget;

    delete hallTroopList;
    delete barrackEmpty;
    delete barrackTroopQueueWidget;
    delete barrackContent;
    delete barnEmpty;
    delete barnTroopQueueWidget;
    delete barnContent;
    delete workshopEmpty;
    delete workshopTroopQueueWidget;
    delete workshopContent;
    delete tabs;
    delete tabContainer;

    // The next match starts without anything of this one
    popUpOpen = false;
    troopsInHallIDs.clear();
    troopQueueList.clear();
    troopQueueProgressBars.clear();
    notificationQueue = std::queue<std::string>();
}

void Hud::InitPlayerStats(){
    screen = new HudScreen();

    playerTimer = new Timer (0.5, true);
    playerTimer -> setCallback([&]() {
        screen -> updateResources();
    });
}

void Hud::enableTab(std::string t) {
    if (t == "Barrack") {
        barrackEmpty -> hide();
        barrackContent -> show();
    } else if (t == "Barn") {
        barnEmpty -> hide();
        barnContent -> show();
    } else if (t == "Workshop") {
        workshopEmpty -> hide();
        workshopContent -> show();
    } 

    tabContainer -> refreshLayout();
}

void Hud::disableTab(std::string t) {
    if (t == "Barrack") {
        barrackEmpty->show();
        barrackContent->hide();
    } else if (t == "Barn") {
        barnEmpty->show();
        barnContent->hide();
    } else if (t == "Workshop") {
        workshopEmpty->show();
        workshopContent->hide();
    } 

    tabContainer->refreshLayout();
}

void Hud::showPopup() {
    tabContainer -> show();
    buttonOpenPanel -> setText(tr("Close Panel"));
    popUpOpen = true;
}

void Hud::showPopup(std::string t) {
    bool show = false;
    if (t == "MainBuilding") {
        show = true;
        tabs -> changeActiveTab(0);
    } else if (t == "Barrack") {
        show = true;
        tabs -> changeActiveTab(1);
    } else if (t == "Barn") {
        show = true;
        tabs -> changeActiveTab(2);
    } else if (t == "Workshop") {
        show = true;
        tabs -> changeActiveTab(3);
    }
    if (show) {
        tabContainer -> show();
        buttonOpenPanel -> setText(tr("Close Panel"));
        popUpOpen = true;
    }
}

void Hud::hidePopup() {
    tabContainer -> hide();
    buttonOpenPanel -> setText(tr("Open Panel"));
    popUpOpen = false;
}

void Hud::addTroopToHall(i32 idTroop, std::string t) {
    if (t == "StandardM") {
        hallTroopList -> addOption(tr("Melee footman"));
    } else if (t == "StandardR") {
        hallTroopList -> addOption(tr("Ranged footman"));
    } else if (t == "AdvancedM") {
        hallTroopList -> addOption(tr("Mounted melee unit"));
    } else if (t == "AdvancedR") {
        hallTroopList -> addOption(tr("Mounted ranged unit"));
    } else if (t == "Idol") {
        hallTroopList -> addOption(tr("Idol"));
    } else if (t == "Launcher") {
        hallTroopList -> addOption(tr("Catapult"));
    } else if (t == "Desintegrator") {
        hallTroopList -> addOption(tr("Ram"));
    }
    
    troopsInHallIDs.push_back(idTroop);
    tabContainer -> refreshLayout();
}

void Hud::removeTroopFromHall(i32 idTroop) {
   std::vector<i32>::iterator it = find(troopsInHallIDs.begin(), troopsInHallIDs.end(), idTroop);
   if (it != troopsInHallIDs.end()) {
        i32 nPosition = std::distance(troopsInHallIDs.begin(), it);
        hallTroopList -> removeOption(nPosition);
        troopsInHallIDs.erase(it);
        tabContainer -> refreshLayout();
   }
}
/* Kind of trash code */
void Hud::addTroopToQueue(i32 idTroop, std::string t) {
    if (t == "StandardM") {
        Widget *p = new Widget(barrackTroopQueueWidget);
        p->setVerticalLayout();
        new Label(p, tr("Melee footman"));
        ProgressBar *pb = new ProgressBar(p);
        troopQueueProgressBars . insert(std::pair<i32, ProgressBar*>(idTroop, pb));
        troopQueueList . insert(std::pair<i32, Widget*>(idTroop, p));
    } else if (t == "StandardR") {
        Widget *p = new Widget(barrackTroopQueueWidget);
        p->setVerticalLayout();
        new Label(p, tr("Ranged footman"));
        ProgressBar *pb = new ProgressBar(p);
        troopQueueProgressBars . insert(std::pair<i32, ProgressBar*>(idTroop, pb));
        troopQueueList . insert(std::pair<i32, Widget*>(idTroop, p));
    } else if (t == "AdvancedM") {
        Widget *p = new Widget(barnTroopQueueWidget);
        p->setVerticalLayout();
        new Label(p, tr("Mounted melee unit"));
        ProgressBar *pb = new ProgressBar(p);
        troopQueueProgressBars . insert(std::pair<i32, ProgressBar*>(idTroop, pb));
        troopQueueList . insert(std::pair<i32, Widget*>(idTroop, p));
    } else if (t == "AdvancedR") {
        Widget *p = new Widget(barnTroopQueueWidget);
        p->setVerticalLayout();
        new Label(p, tr("Mounted ranged unit"));
        ProgressBar *pb = new ProgressBar(p);
        troopQueueProgressBars . insert(std::pair<i32, ProgressBar*>(idTroop, pb));
        troopQueueList . insert(std::pair<i32, Widget*>(idTroop, p));
    } else if (t == "Idol") {
        Widget *p = new Widget(barnTroopQueueWidget);
        p->setVerticalLayout();
        new Label(p, tr("Idol"));
        ProgressBar *pb = new ProgressBar(p);
        troopQueueProgressBars . insert(std::pair<i32, ProgressBar*>(idTroop, pb));
        troopQueueList . insert(std::pair<i32, Widget*>(idTroop, p));
    } else if (t == "Launcher") {
        Widget *p = new Widget(workshopTroopQueueWidget);
        p->setVerticalLayout();
        new Label(p, tr("Catapult"));
        ProgressBar *pb = new ProgressBar(p);
        troopQueueProgressBars . insert(std::pair<i32, ProgressBar*>(idTroop, pb));
        troopQueueList . insert(std::pair<i32, Widget*>(idTroop, p));
    } else if (t == "Desintegrator") {
        Widget *p = new Widget(workshopTroopQueueWidget);
        p->setVerticalLayout();
        new Label(p, tr("Ram"));
        ProgressBar *pb = new ProgressBar(p);
        troopQueueProgressBars . insert(std::pair<i32, ProgressBar*>(idTroop, pb));
        troopQueueList . insert(std::pair<i32, Widget*>(idTroop, p));
    }

    tabContainer->refreshLayout();
}

void Hud::modifyTroopFromQueue(i32 idTroop, f32 newValue) {
    std::map<i32,ProgressBar*>::iterator it = troopQueueProgressBars . find(idTroop);
    if (it != troopQueueProgressBars.end()) {
        it -> second -> setValue(newValue);
    }
    tabContainer->refreshLayout();
}

void Hud::removeTroopFromQueue(i32 idTroop) {
    std::map<i32,ProgressBar*>::iterator it = troopQueueProgressBars . find(idTroop);
    if (it != troopQueueProgressBars.end()) {
        troopQueueProgressBars.erase(it);
    }
    std::map<i32, Widget*>::iterator it2 = troopQueueList . find(idTroop);
    if (it2 != troopQueueList.end()) {
        delete it2->second;
        troopQueueList . erase(it2);
        Window::Instance()->getGUIEnvironment()->performLayout();
    }
}

void Hud::updatePositions() {
    buttonOpenPanel -> setPosition(Vector2<i32>(100,20));

    buildingsPanel->setPosition(Vector2<i32>(20, 640));

    tabContainer->center();
}

void Hud::addToastToQueue(std::string s) {
	notificationQueue.push(s);
}

void Hud::showToast(std::string s) {
    screen -> setToast(s);
}

void Hud::hideToast() {
    screen -> setToast("");
}

void Hud::setProgressBar(f32 a){
	if (loadingScreen != nullptr) loadingScreen -> setProgress(a);
}

void Hud::showProgressBar(bool a){
	delete loadingScreen;
	loadingScreen = a ? new LoadingScreen() : nullptr;
}

void Hud::setButtonStatus(std::string t, bool status) {
    if (t == "Barn") {
        if (status) buttonBarn -> show();
        else buttonBarn -> hide();
    } else if (t == "Barrack") {
        if (status) buttonBarrack -> show();
        else buttonBarrack -> hide();
    } else if (t == "Hospital") {
        if (status) buttonHospital -> show();
        else buttonHospital -> hide();
    } else if (t == "House") {
        if (status) buttonHouse -> show();
        else buttonHouse -> hide();
    } else if (t == "Market") {
        if (status) buttonMarket -> show();
        else buttonMarket -> hide();
    } else if (t == "Quarry") {
        if (status) buttonQuarry -> show();
        else buttonQuarry -> hide();
    } else if (t == "School") {
        if (status) buttonSchool -> show();
        else buttonSchool -> hide();
    } else if (t == "Siderurgy") {
        if (status) buttonSiderurgy -> show();
        else buttonSiderurgy -> hide();
    } else if (t == "Tower") {
        if (status) buttonTower -> show();
        else buttonTower -> hide();
    } else if (t == "Wall") {
        if (status) buttonWall -> show();
        else buttonWall -> hide();
    } else if (t == "Workshop") {
        if (status) buttonWorkshop -> show();
        else buttonWorkshop -> hide();
    } else if (t == "expandableTerrain") {
        if (status) buttonExpandTerrain -> show();
        else buttonExpandTerrain -> hide();
    } 
    
    adjustMenuVisibility();
    buildingsPanel -> refreshLayout();
}

void Hud::adjustMenuVisibility() {
    if (!buttonSiderurgy -> isVisible() && !buttonQuarry -> isVisible() && !buttonHouse -> isVisible()) resourceWidget -> hide();
    else resourceWidget -> show();

    if (!buttonSchool -> isVisible() && !buttonMarket -> isVisible() && !buttonHospital -> isVisible()) serviceWidget -> hide();
    else serviceWidget -> show();

    if (!buttonBarrack -> isVisible() && !buttonBarn -> isVisible() && !buttonWorkshop -> isVisible()) militaryWidget -> hide();
    else militaryWidget -> show();

    if (!buttonTower -> isVisible() && !buttonWall -> isVisible()) defenseWidget -> hide();
    else defenseWidget -> show();

    if (!buttonExpandTerrain -> isVisible() && !militaryWidget -> isVisible()) generalWidget -> hide();
    else generalWidget -> show();

    if (!generalWidget -> isVisible() && !resourceWidget -> isVisible() && !serviceWidget -> isVisible() && !militaryWidget -> isVisible() && !defenseWidget->isVisible()) buildingsPanel -> hide();
    else buildingsPanel -> show();
}

bool Hud::getPopUpOpen() {
    return popUpOpen;
}
