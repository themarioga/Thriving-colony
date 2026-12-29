#ifndef LANGUAGE_H
#define LANGUAGE_H

#include <string>
#include <vector>
#include <Types.h>

/**
 * @brief Languages of the texts of the game. In the code they are written in English, and the
 * others are in media/languages, in a JSON with each English text and its translation.
 */

/**
 * @brief Translate a text to the language in use. If it has no translation, it is returned as is.
 */
std::string tr(const std::string &);

/**
 * @brief Get the names of the languages, each one written in itself.
 */
std::vector<std::string> getLanguages();

/**
 * @brief Get the language in use: the one that the player chose the last time, or English.
 *
 * @return i32 position in getLanguages().
 */
i32 getLanguage();

/**
 * @brief Change the language and remember it for the next time. It is used by the texts that are
 * created from then on.
 *
 * @param i32 position in getLanguages().
 */
void setLanguage(i32);

#endif
