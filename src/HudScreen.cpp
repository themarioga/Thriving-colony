#include "HudScreen.h"
#include "Hud.h"
#include "Human.h"
#include "Language.h"
#include "Map.h"
#include "IOEngine/IO.h"

#include <RmlUi/Core/DataModelHandle.h>
#include <algorithm>

struct UnitTexts {
    const char *type;
    // Where it is trained
    const char *trainer;
    const char *name;
    // For the boxes of the town hall
    const char *shortName;
    const char *description;
};

static const UnitTexts UNITS[] = {
    {"StandardM", "Barrack", "Melee footman", "Melee", "Create a melee unit that moves around by feet"},
    {"StandardR", "Barrack", "Ranged footman", "Ranged", "Create a ranged unit that moves around by feet"},
    {"AdvancedM", "Barn", "Mounted melee unit", "Mounted melee unit", "Create a melee unit that rides a mighty beast"},
    {"AdvancedR", "Barn", "Mounted ranged unit", "Mounted ranged unit", "Create a ranged unit that rides a mighty beast"},
    {"Idol", "Barn", "Idol", "Idol", "Create a overwhelmingly powerful creature to destroy your enemies"},
    {"Desintegrator", "Workshop", "Ram", "Ram", "Create a ram that specializes in destroying buildings"},
    {"Launcher", "Workshop", "Catapult", "Catapult", "Create a catapult that heavy area of damage"},
};

static const UnitTexts *findUnit(const std::string &type) {
    for (const UnitTexts &u : UNITS) {
        if (type == u.type) return &u;
    }
    return nullptr;
}

// The effects come from the same data as the rules, so that they always agree
static std::string buildingTooltip(const std::string &type, const std::string &description) {
    const BuildingData &data = Human::Instance() -> getBuildingManager() -> getBuildingData(type);
    std::string text = description;
    if (data.citizensVariation > 0) text += "\n" + tr("Denizens") + " +" + std::to_string(data.citizensVariation);
    if (data.happinessVariation > 0) text += "\n" + tr("Happiness") + " +" + std::to_string(data.happinessVariation);
    if (type == "Siderurgy") text += "\n" + tr("Metal/second") + " +" + std::to_string(Map::Instance() -> getMetalProductivity());
    if (type == "Quarry") text += "\n" + tr("Crystal/second") + " +" + std::to_string(Map::Instance() -> getCrystalProductivity());
    return text;
}

// The pictures have the names of the types (extras/iconGenerator)
static std::string iconPath(const std::string &name) {
    return "images/" + Map::Instance() -> getHumanBreed() + "/" + name + ".tga";
}

HudScreen::HudScreen() {
    metal = crystal = people = citizens = warriors = happiness = 0;
    anyGroup = false;
    panelVisible = false;
    hallIcon = iconPath("MainBuilding");
    barOpen = true;
    cityOpen = false;
    tab = 0;
    chosenTroop = -1;
    createButtons();

    open("media/ui/hud.rml", "hud", [this](Rml::DataModelConstructor &model) {
        model.Bind("metal", &metal);
        model.Bind("crystal", &crystal);
        model.Bind("people", &people);
        model.Bind("citizens", &citizens);
        model.Bind("warriors", &warriors);
        model.Bind("happiness", &happiness);
        model.Bind("toast", &toast);
        model.Bind("hint", &hint);
        model.Bind("highlight", &highlight);

        if (auto button = model.RegisterStruct<Button>()) {
            button.RegisterMember("type", &Button::type);
            button.RegisterMember("text", &Button::text);
            button.RegisterMember("tooltip", &Button::tooltip);
            button.RegisterMember("metal", &Button::metal);
            button.RegisterMember("crystal", &Button::crystal);
            button.RegisterMember("citizens", &Button::citizens);
            button.RegisterMember("icon", &Button::icon);
            button.RegisterMember("icon_off", &Button::iconOff);
            button.RegisterMember("visible", &Button::visible);
            button.RegisterMember("affordable", &Button::affordable);
            button.RegisterMember("metal_missing", &Button::metalMissing);
            button.RegisterMember("crystal_missing", &Button::crystalMissing);
            button.RegisterMember("citizens_missing", &Button::citizensMissing);
        }
        model.RegisterArray<std::vector<Button>>();

        if (auto group = model.RegisterStruct<Group>()) {
            group.RegisterMember("title", &Group::title);
            group.RegisterMember("buttons", &Group::buttons);
            group.RegisterMember("visible", &Group::visible);
        }
        model.RegisterArray<std::vector<Group>>();
        model.Bind("groups", &groups);
        model.Bind("any_group", &anyGroup);
        model.Bind("panel_visible", &panelVisible);
        model.Bind("hall_icon", &hallIcon);
        model.Bind("bar_open", &barOpen);

        if (auto troop = model.RegisterStruct<QueuedTroop>()) {
            troop.RegisterMember("name", &QueuedTroop::name);
            troop.RegisterMember("icon", &QueuedTroop::icon);
            troop.RegisterMember("progress", &QueuedTroop::progress);
        }
        model.RegisterArray<std::vector<QueuedTroop>>();

        if (auto trainer = model.RegisterStruct<Trainer>()) {
            trainer.RegisterMember("type", &Trainer::type);
            trainer.RegisterMember("name", &Trainer::name);
            trainer.RegisterMember("icon", &Trainer::icon);
            trainer.RegisterMember("active", &Trainer::active);
            trainer.RegisterMember("units", &Trainer::units);
            trainer.RegisterMember("queue", &Trainer::queue);
        }
        model.RegisterArray<std::vector<Trainer>>();
        model.Bind("trainers", &trainers);

        if (auto troop = model.RegisterStruct<HallTroop>()) {
            troop.RegisterMember("id", &HallTroop::id);
            troop.RegisterMember("name", &HallTroop::name);
            troop.RegisterMember("icon", &HallTroop::icon);
        }
        model.RegisterArray<std::vector<HallTroop>>();
        model.Bind("hall", &hall);
        model.Bind("chosen_troop", &chosenTroop);
        model.Bind("city_open", &cityOpen);
        model.Bind("tab", &tab);

        bindAction(model, "press", [this](const std::string &type) { pressButton(type); });
        bindAction(model, "city", [this](const std::string &action) { pressCity(action); });
        bindAction(model, "train", [this](const std::string &type) {
            Human::Instance() -> getUnitManager() -> createTroop(type);
            updateResources();
        });
    });
    updateResources();
}

void HudScreen::createButtons() {
    auto button = [](const std::string &type, const std::string &text, const std::string &tooltip, i32 metal, i32 crystal, i32 citizens) {
        return Button{type, text, tooltip, metal, crystal, citizens, iconPath(type), iconPath(type + "-off"), false, true, false, false, false};
    };
    auto building = [&button](const char *type, const char *text, const char *description) {
        const BuildingData &data = Human::Instance() -> getBuildingManager() -> getBuildingData(type);
        return button(type, tr(text), buildingTooltip(type, tr(description)), data.metalCost, data.crystalCost, 0);
    };

    Button expand = button("expandableTerrain", tr("Expand"), tr("Purchase a terrain expansion that will allow you to build a bigger city."), Player::EXPANSION_COST, 0, 0);
    expand.icon = expand.iconOff = "images/expand.tga";

    groups = {
        {"resource", tr("Resource buildings"), {
            building("House", "Home", "Build a home that will increase your total citizens."),
            building("Siderurgy", "Siderurgy", "Build a siderurgy that will produce metal over time."),
            building("Quarry", "Quarry", "Build a quarry that will produce crystal over time."),
        }, false},
        {"service", tr("Service buildings"), {
            building("School", "Research lab", "Build a school that will improve your citizens happiness."),
            building("Market", "Market", "Build a market that will improve your citizens happiness."),
            building("Hospital", "Hospital", "Build a hospital that will improve your citizens happiness."),
        }, false},
        {"military", tr("Military buildings"), {
            building("Barrack", "Infantry", "Build a barrack that will allow you to train basic military units."),
            building("Barn", "Creature lab", "Build a barn that will allow you to train mounted military units."),
            building("Workshop", "War factory", "Build a workshop that will allow you to create siege weapons."),
        }, false},
        {"defense", tr("Defensive buildings"), {
            building("Tower", "Watchtower", "Build a tower that will protect your city from outsiders by attacking them."),
            building("Wall", "Wall", "Build a wall that will protect your city from outsiders."),
        }, false},
        {"general", tr("General functions"), {expand}, false},
    };

    // In the order of their tabs
    for (const char *type : {"Barrack", "Barn", "Workshop"}) {
        Trainer trainer = {type, tr(type), iconPath(type), false, {}, {}};
        for (const UnitTexts &u : UNITS) {
            if (trainer.type != u.trainer) continue;
            const UnitData &data = Human::Instance() -> getUnitManager() -> getUnitData(u.type);
            std::string tooltip = tr(u.description);
            if (data.citizensVariation > 0) tooltip += "\n" + tr("Citizens") + " -" + std::to_string(data.citizensVariation);
            trainer.units.push_back(button(u.type, tr(u.name), tooltip, data.metalCost, data.crystalCost, data.citizensVariation));
        }
        trainers.push_back(trainer);
    }
}

void HudScreen::updateResources() {
    Human *human = Human::Instance();
    setData("metal", metal, human -> metalAmount);
    setData("crystal", crystal, human -> crystalAmount);
    setData("people", people, human -> getMaxPeople());
    setData("citizens", citizens, human -> getCitizens());
    setData("warriors", warriors, human -> getUnitManager() -> getUnitFighters());
    setData("happiness", happiness, human -> getHappiness());
    updateButtons();
}

bool HudScreen::updateButton(Button &button, bool affordable) {
    const bool metalMissing = !Human::Instance() -> isSolvent(button.metal, 0, 0);
    const bool crystalMissing = !Human::Instance() -> isSolvent(0, button.crystal, 0);
    const bool citizensMissing = !Human::Instance() -> isSolvent(0, 0, button.citizens);
    if (button.affordable == affordable && button.metalMissing == metalMissing && button.crystalMissing == crystalMissing
        && button.citizensMissing == citizensMissing) return false;

    button.affordable = affordable;
    button.metalMissing = metalMissing;
    button.crystalMissing = crystalMissing;
    button.citizensMissing = citizensMissing;
    return true;
}

void HudScreen::updateButtons() {
    Human *human = Human::Instance();
    bool changed = false;
    for (Group &group : groups) {
        for (Button &button : group.buttons) {
            const bool affordable = button.type == "expandableTerrain" ? human -> canIncreaseBuildableRange() : human -> getBuildingManager() -> checkCanPay(button.type);
            changed = updateButton(button, affordable) || changed;
        }
    }
    if (changed) dataChanged("groups");

    changed = false;
    for (Trainer &trainer : trainers) {
        for (Button &button : trainer.units) {
            const bool affordable = human -> getUnitManager() -> checkCanPay(button.type) && !human -> getUnitManager() -> isQueueFull(button.type);
            changed = updateButton(button, affordable) || changed;
        }
    }
    if (changed) dataChanged("trainers");
}

void HudScreen::setToast(const std::string &text) {
    setData("toast", toast, text);
}

void HudScreen::setHint(const std::string &text) {
    setData("hint", hint, text);
}

void HudScreen::setHighlight(const std::string &type) {
    std::string button = type;
    const UnitTexts *unit = findUnit(type);
    const bool inCity = unit != nullptr || type == "deploy";
    if (inCity) {
        const std::string wanted = unit != nullptr ? unit -> trainer : "main";
        const std::string shown = tab == 0 ? "main" : trainers[tab - 1].type;
        if (!cityOpen) button = "panel";
        else if (shown != wanted) button = "tab-" + wanted;
    }
    if (!button.empty() && !barOpen && !(inCity && cityOpen)) button = "bar";
    setData("highlight", highlight, button);
}

void HudScreen::setButtonVisible(const std::string &type, bool visible) {
    // The panel of the city is useful if there is something to do in it
    bool any = false, panel = false;
    for (Group &group : groups) {
        for (Button &button : group.buttons) {
            if (button.type == type) button.visible = visible;
        }
        group.visible = std::any_of(group.buttons.begin(), group.buttons.end(), [](const Button &b) { return b.visible; });
        any = any || group.visible;
        if (group.type == "military" || group.type == "general") panel = panel || group.visible;
    }
    dataChanged("groups");
    setData("any_group", anyGroup, any);
    setData("panel_visible", panelVisible, panel);
}

void HudScreen::pressButton(const std::string &type) {
    if (type == "panel") {
        setCityOpen(!cityOpen);
    } else if (type == "expandableTerrain") {
        if (Human::Instance() -> increaseBuildableRange()) {
            Hud::Instance() -> addToastToQueue(tr("The terrain has been expanded"));
            updateResources();
        }
    } else {
        Human::Instance() -> getBuildingManager() -> setBuildingMode(type);
    }
}

void HudScreen::pressCity(const std::string &action) {
    if (action == "retract") {
        IO::Instance() -> getEventManager() -> triggerEvent("RetractTroopsHuman");
        return;
    }

    if (action == "deploy") {
        if (!hall.empty()) Human::Instance() -> getUnitManager() -> startDeployingTroop(chosenTroop);
    } else if (action == "deploy_all") {
        Human::Instance() -> getUnitManager() -> startDeployingAllTroops();
    }
    setCityOpen(false);
}

void HudScreen::setCityOpen(bool open) {
    setData("city_open", cityOpen, open);
}

bool HudScreen::isCityOpen() const {
    return cityOpen;
}

void HudScreen::openCity(const std::string &type) {
    i32 found = type == "MainBuilding" ? 0 : -1;
    for (std::size_t i = 0; i < trainers.size(); i++) {
        if (trainers[i].type == type) found = i + 1;
    }
    if (found < 0) return;

    setData("tab", tab, found);
    setCityOpen(true);
}

void HudScreen::setBuildingActive(const std::string &type, bool active) {
    for (Trainer &trainer : trainers) {
        if (trainer.type == type) trainer.active = active;
    }
    dataChanged("trainers");
}

void HudScreen::addTroopToHall(i32 id, const std::string &type) {
    const UnitTexts *unit = findUnit(type);
    if (unit == nullptr) return;
    if (hall.empty()) setData("chosen_troop", chosenTroop, id);
    hall.push_back({id, tr(unit -> shortName), iconPath(type)});
    dataChanged("hall");
}

void HudScreen::removeTroopFromHall(i32 id) {
    auto troop = std::find_if(hall.begin(), hall.end(), [id](const HallTroop &t) { return t.id == id; });
    if (troop == hall.end()) return;

    troop = hall.erase(troop);
    dataChanged("hall");
    // The one that is now in its place
    if (id == chosenTroop && !hall.empty()) setData("chosen_troop", chosenTroop, troop != hall.end() ? troop -> id : hall.back().id);
}

void HudScreen::addTroopToQueue(i32 id, const std::string &type) {
    const UnitTexts *unit = findUnit(type);
    if (unit == nullptr) return;
    for (Trainer &trainer : trainers) {
        if (trainer.type == unit -> trainer) trainer.queue.push_back({id, tr(unit -> name), iconPath(type), 0});
    }
    dataChanged("trainers");
    updateButtons();
}

void HudScreen::setTroopProgress(i32 id, f32 value) {
    const i32 progress = value * 100;
    for (Trainer &trainer : trainers) {
        for (QueuedTroop &troop : trainer.queue) {
            if (troop.id != id || troop.progress == progress) continue;
            troop.progress = progress;
            dataChanged("trainers");
        }
    }
}

void HudScreen::removeTroopFromQueue(i32 id) {
    for (Trainer &trainer : trainers) {
        trainer.queue.erase(std::remove_if(trainer.queue.begin(), trainer.queue.end(), [id](const QueuedTroop &t) { return t.id == id; }), trainer.queue.end());
    }
    dataChanged("trainers");
    updateButtons();
}
