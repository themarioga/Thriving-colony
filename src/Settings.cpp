#include "Settings.h"
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <sys/stat.h>

// Empty if there is not any folder for the settings
static std::string getFolder(bool create) {
    std::string path;
    const char *config = std::getenv("XDG_CONFIG_HOME");
    const char *home = std::getenv("HOME");
    if (config != nullptr && config[0] == '/') path = config;
    else if (home != nullptr && home[0] == '/') path = std::string(home) + "/.config";
    else return "";

    if (create) mkdir(path.c_str(), 0700);
    path += "/thriving-colony";
    if (create) mkdir(path.c_str(), 0755);
    return path;
}

std::string loadSetting(const std::string &name) {
    std::string value;
    std::ifstream file(getFolder(false) + "/" + name);
    std::getline(file, value);
    return value;
}

void saveSetting(const std::string &name, const std::string &value) {
    std::ofstream file(getFolder(true) + "/" + name);
    file << value << std::endl;
    if (!file) std::cerr << "Aviso: no se ha podido guardar el ajuste " << name << std::endl;
}
