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
    const char *button;
    const char *description;
};

static const UnitTexts UNITS[] = {
    {"StandardM", "Barrack", "Melee footman", "Create melee footman", "Create a melee unit that moves around by feet"},
    {"StandardR", "Barrack", "Ranged footman", "Create ranged footman", "Create a ranged unit that moves around by feet"},
    {"AdvancedM", "Barn", "Mounted melee unit", "Create mounted melee unit", "Create a melee unit that rides a mighty beast"},
    {"AdvancedR", "Barn", "Mounted ranged unit", "Create mounted ranged unit", "Create a ranged unit that rides a mighty beast"},
    {"Idol", "Barn", "Idol", "Create idol", "Create a overwhelmingly powerful creature to destroy your enemies"},
    {"Desintegrator", "Workshop", "Ram", "Create ram", "Create a ram that specializes in destroying buildings"},
    {"Launcher", "Workshop", "Catapult", "Create catapult", "Create a catapult that heavy area of damage"},
};

static const UnitTexts *findUnit(const std::string &type) {
    for (const UnitTexts &u : UNITS) {
        if (type == u.type) return &u;
    }
    return nullptr;
}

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

HudScreen::HudScreen() {
    metal = crystal = people = citizens = warriors = happiness = 0;
    anyGroup = false;
    cityOpen = false;
    tab = 0;
    createButtons();

    open("media/ui/hud.rml", "hud", [this](Rml::DataModelConstructor &model) {
        model.Bind("metal", &metal);
        model.Bind("crystal", &crystal);
        model.Bind("people", &people);
        model.Bind("citizens", &citizens);
        model.Bind("warriors", &warriors);
        model.Bind("happiness", &happiness);
        model.Bind("toast", &toast);

        if (auto button = model.RegisterStruct<Button>()) {
            button.RegisterMember("type", &Button::type);
            button.RegisterMember("text", &Button::text);
            button.RegisterMember("tooltip", &Button::tooltip);
            button.RegisterMember("visible", &Button::visible);
        }
        model.RegisterArray<std::vector<Button>>();

        if (auto group = model.RegisterStruct<Group>()) {
            group.RegisterMember("style", &Group::style);
            group.RegisterMember("title", &Group::title);
            group.RegisterMember("buttons", &Group::buttons);
            group.RegisterMember("visible", &Group::visible);
        }
        model.RegisterArray<std::vector<Group>>();
        model.Bind("groups", &groups);
        model.Bind("any_group", &anyGroup);

        if (auto troop = model.RegisterStruct<QueuedTroop>()) {
            troop.RegisterMember("name", &QueuedTroop::name);
            troop.RegisterMember("progress", &QueuedTroop::progress);
        }
        model.RegisterArray<std::vector<QueuedTroop>>();

        if (auto trainer = model.RegisterStruct<Trainer>()) {
            trainer.RegisterMember("active", &Trainer::active);
            trainer.RegisterMember("units", &Trainer::units);
            trainer.RegisterMember("queue", &Trainer::queue);
        }
        model.RegisterArray<std::vector<Trainer>>();
        model.Bind("trainers", &trainers);
        model.Bind("city_open", &cityOpen);
        model.Bind("tab", &tab);

        bindAction(model, "press", [this](const std::string &type) { pressButton(type); });
        bindAction(model, "city", [this](const std::string &action) { pressCity(action); });
        bindAction(model, "train", [](const std::string &type) { Human::Instance() -> getUnitManager() -> createTroop(type); });
    });
    updateResources();
    showHall();
}

void HudScreen::createButtons() {
    auto building = [](const char *type, const char *text, const char *description) {
        return Button{type, tr(text), buildingTooltip(type, tr(description)), false};
    };

    groups = {
        {"group general", tr("General functions"), {
            {"expandableTerrain", tr("Expand terrain"), tr("Purchase a terrain expansion that will allow you to build a bigger city.") + costText(Player::EXPANSION_COST, 0), false},
            {"panel", tr("Open Panel"), tr("Open your panel to manage your city."), true},
        }, false},
        {"group resource", tr("Resource buildings"), {
            building("House", "Home", "Build a home that will increase your total citizens."),
            building("Siderurgy", "Siderurgy", "Build a siderurgy that will produce metal over time."),
            building("Quarry", "Crystal quarry", "Build a quarry that will produce crystal over time."),
        }, false},
        {"group service", tr("Service buildings"), {
            building("School", "Research lab", "Build a school that will improve your citizens happiness."),
            building("Market", "Resource center", "Build a market that will improve your citizens happiness."),
            building("Hospital", "Healing center", "Build a hospital that will improve your citizens happiness."),
        }, false},
        {"group military", tr("Military buildings"), {
            building("Barrack", "Infantry center", "Build a barrack that will allow you to train basic military units."),
            building("Barn", "Creature lab", "Build a barn that will allow you to train mounted military units."),
            building("Workshop", "War factory", "Build a workshop that will allow you to create siege weapons."),
        }, false},
        {"group defense", tr("Defensive buildings"), {
            building("Tower", "Watchtower", "Build a tower that will protect your city from outsiders by attacking them."),
            building("Wall", "Wall", "Build a wall that will protect your city from outsiders."),
        }, false},
    };

    // In the order of their tabs
    for (const char *type : {"Barrack", "Barn", "Workshop"}) {
        Trainer trainer = {type, false, {}, {}};
        for (const UnitTexts &u : UNITS) {
            if (trainer.type != u.trainer) continue;
            trainer.units.push_back({u.type, tr(u.button), unitTooltip(u.type, tr(u.description)), true});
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
}

void HudScreen::setToast(const std::string &text) {
    setData("toast", toast, text);
}

void HudScreen::setButtonVisible(const std::string &type, bool visible) {
    for (Group &group : groups) {
        for (Button &button : group.buttons) {
            if (button.type == type) button.visible = visible;
        }
    }

    // The button of the panel does not count: it is useful if there is something else to do in it
    bool military = false, any = false;
    for (std::size_t i = groups.size(); i-- > 0;) {
        Group &group = groups[i];
        const bool general = group.style == "group general";
        group.visible = std::any_of(group.buttons.begin(), group.buttons.end(), [](const Button &b) { return b.visible && b.type != "panel"; });
        if (group.style == "group military") military = group.visible;
        // It is the first one, so the military one is already known
        if (general) group.visible = group.visible || military;
        any = any || group.visible;
    }
    dataChanged("groups");
    setData("any_group", anyGroup, any);
}

void HudScreen::pressButton(const std::string &type) {
    if (type == "panel") {
        setCityOpen(!cityOpen);
    } else if (type == "expandableTerrain") {
        if (Human::Instance() -> increaseBuildableRange()) {
            Hud::Instance() -> addToastToQueue(tr("The terrain has been expanded"));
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
        const i32 index = getSelected("hall");
        if (index >= 0 && index < (i32)hall.size()) Human::Instance() -> getUnitManager() -> startDeployingTroop(hall[index].id);
    } else if (action == "deploy_all") {
        Human::Instance() -> getUnitManager() -> startDeployingAllTroops();
    }
    setCityOpen(false);
}

void HudScreen::setCityOpen(bool open) {
    if (open == cityOpen) return;
    setData("city_open", cityOpen, open);

    for (Group &group : groups) {
        for (Button &button : group.buttons) {
            if (button.type == "panel") button.text = tr(open ? "Close Panel" : "Open Panel");
        }
    }
    dataChanged("groups");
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
    hall.push_back({id, unit -> name});
    showHall();
}

void HudScreen::removeTroopFromHall(i32 id) {
    const i32 selected = getSelected("hall");
    for (std::size_t i = 0; i < hall.size(); i++) {
        if (hall[i].id != id) continue;
        hall.erase(hall.begin() + i);
        showHall();
        // The same one is still selected, although now it is in another position
        if ((i32)i < selected) setSelected("hall", selected - 1);
        return;
    }
}

void HudScreen::showHall() {
    std::vector<std::string> names;
    for (const HallTroop &troop : hall) names.push_back(troop.name);
    setOptions("hall", names, std::max(getSelected("hall"), 0));
    setVisible("hall", !hall.empty());
}

void HudScreen::addTroopToQueue(i32 id, const std::string &type) {
    const UnitTexts *unit = findUnit(type);
    if (unit == nullptr) return;
    for (Trainer &trainer : trainers) {
        if (trainer.type == unit -> trainer) trainer.queue.push_back({id, tr(unit -> name), 0});
    }
    dataChanged("trainers");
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
}
