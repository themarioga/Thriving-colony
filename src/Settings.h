#ifndef SETTINGS_H
#define SETTINGS_H

#include <string>

/**
 * @brief What the player chooses in the options. Each setting is a file in the folder for the
 * settings of the user, outside of the project: ~/.config/thriving-colony
 */

/**
 * @brief Get the value of a setting. Empty if it has not been saved.
 */
std::string loadSetting(const std::string &name);

/**
 * @brief Save the value of a setting for the next time that the game is opened.
 */
void saveSetting(const std::string &name, const std::string &value);

#endif
