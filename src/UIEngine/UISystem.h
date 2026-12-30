#ifndef UISYSTEM_H
#define UISYSTEM_H

#include <RmlUi/Core/SystemInterface.h>

/**
 * @class UISystem
 * @brief What RmlUi needs from the game: the time and where to write its messages.
 */
class UISystem : public Rml::SystemInterface {
    public:
        double GetElapsedTime() override;

        /**
         * @brief Write the warnings and errors in the console. The other messages are only written
         * if the game is compiled with UIDEBUG.
         *
         * @return true always, so that the game goes on.
         */
        bool LogMessage(Rml::Log::Type, const Rml::String &) override;

        /**
         * @brief The cursor is always the one that the game chooses.
         */
        void SetMouseCursor(const Rml::String &) override;
};

#endif
