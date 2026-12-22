#include "settings.hpp"
#include "ui.hpp"

#include <cstdio>
#include <sys/stat.h>

namespace
{
    constexpr const char* SETTINGS_PATH = "sdmc:/3ds/3DSML/settings.cfg";
    Settings::State state = { Settings::Theme::Warm, true, 0 };

}

namespace Settings
{
    void Load()
    {
        state = { Theme::Warm, true, 0 };
        FILE* file = std::fopen(SETTINGS_PATH, "rb");
        if (!file)
            return;

        unsigned char values[3] = {};
        if (std::fread(values, sizeof(values), 1, file) == 1)
        {
            if (values[0] < static_cast<unsigned char>(Theme::Count))
                state.theme = static_cast<Theme>(values[0]);
            state.animations = values[1] != 0;
            state.lastApp = values[2] < 5 ? values[2] : 0;
        }
        std::fclose(file);
    }

    void Save()
    {
        // The directory is created by the user-facing settings flow only once.
        // mkdir is safe here and avoids requiring a separate installer step.
        mkdir("sdmc:/3ds", 0777);
        mkdir("sdmc:/3ds/3DSML", 0777);
        FILE* file = std::fopen(SETTINGS_PATH, "wb");
        if (!file)
            return;

        const unsigned char values[3] = {
            static_cast<unsigned char>(state.theme),
            static_cast<unsigned char>(state.animations ? 1 : 0),
            state.lastApp
        };
        std::fwrite(values, sizeof(values), 1, file);
        std::fclose(file);
    }

    const State& Current()
    {
        return state;
    }

    Theme NextTheme()
    {
        state.theme = static_cast<Theme>((static_cast<unsigned>(state.theme) + 1) %
            static_cast<unsigned>(Theme::Count));
        return state.theme;
    }

    Theme PreviousTheme()
    {
        const unsigned count = static_cast<unsigned>(Theme::Count);
        state.theme = static_cast<Theme>((static_cast<unsigned>(state.theme) + count - 1) % count);
        return state.theme;
    }

    const char* ThemeName()
    {
        switch (state.theme)
        {
            case Theme::Midnight: return "Midnight";
            case Theme::Mint: return "Mint";
            default: return "Warm";
        }
    }

    void SetAnimations(bool enabled)
    {
        state.animations = enabled;
    }

    void SetLastApp(u8 app)
    {
        state.lastApp = app < 5 ? app : 0;
    }

    void Reset()
    {
        state = { Theme::Warm, true, 0 };
        Save();
    }
}
