#ifndef SYMBOLS_H
#define SYMBOLS_H

#include <string>
#include "image.h"

/**
 * @brief Draw a symbol over an image, in white.
 *
 * @param std::string name.
 * @param float x, y and side of the square where it is drawn, in pixels.
 */
void drawSymbol(Image &, const std::string &, float, float, float);

/**
 * @brief Create the frames, the grain of the stone, the symbols and the crystals.
 *
 * @param std::string folder.
 */
void createCommonImages(const std::string &);

#endif
