#include "Language.h"
#include "Settings.h"
#include <fstream>
#include <iostream>
#include <map>
#include <json/json.hpp>

struct LanguageData {
    std::string code;
    std::string name;
};

static const std::vector<LanguageData> LANGUAGES = {
    {"en", "English"},
    {"es", "Español"}
};

// -1 until it is loaded for the first time
static i32 current = -1;
static std::map<std::string, std::string> texts;

static void load(i32 language) {
    current = language;
    texts.clear();
    if (current == 0) return;

    const std::string path = "media/languages/" + LANGUAGES[current].code + ".json";
    try {
        nlohmann::json j;
        std::ifstream file(path);
        file >> j;
        for (nlohmann::json::iterator it = j.begin(); it != j.end(); ++it) {
            texts[it.key()] = it.value().get<std::string>();
        }
    } catch (const std::exception &e) {
        std::cerr << "Aviso: no se ha podido leer el idioma de " << path << ": " << e.what() << std::endl;
    }
}

std::vector<std::string> getLanguages() {
    std::vector<std::string> names;
    for (const LanguageData &l : LANGUAGES) names.push_back(l.name);
    return names;
}

i32 getLanguage() {
    if (current < 0) {
        const std::string saved = loadSetting("language");
        i32 language = 0;
        for (std::size_t i = 0; i < LANGUAGES.size(); i++) {
            if (LANGUAGES[i].code == saved) language = i;
        }
        load(language);
    }
    return current;
}

void setLanguage(i32 language) {
    if (language < 0 || language >= (i32)LANGUAGES.size() || language == getLanguage()) return;
    load(language);
    saveSetting("language", LANGUAGES[language].code);
}

std::string tr(const std::string &text) {
    getLanguage();
    std::map<std::string, std::string>::const_iterator it = texts.find(text);
    return (it != texts.end()) ? it->second : text;
}
