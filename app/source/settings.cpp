#include "settings.hpp"
#include <cstdio>
#include <sys/stat.h>

namespace
{
    constexpr const char* SETTINGS_PATH = "sdmc:/3ds/3DSML/settings.cfg";
    constexpr u32 SETTINGS_MAGIC = 0x334D4C53;
    constexpr u8 SETTINGS_VERSION = 1;
    struct DiskState
    {
        u32 magic;
        u8 version;
        u8 theme;
        u8 animations;
        u8 lastApp;
    };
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

        std::fseek(file, 0, SEEK_END);
        const long fileSize = std::ftell(file);
        std::rewind(file);
        DiskState disk = {};
        if (fileSize == static_cast<long>(sizeof(disk)) &&
            std::fread(&disk, sizeof(disk), 1, file) == 1 &&
            disk.magic == SETTINGS_MAGIC && disk.version == SETTINGS_VERSION)
        {
            if (disk.theme < static_cast<unsigned char>(Theme::Count))
                state.theme = static_cast<Theme>(disk.theme);
            state.animations = disk.animations != 0;
            state.lastApp = disk.lastApp < 5 ? disk.lastApp : 0;
        }
        else
        {
            // Read the three-byte format used by v0.2.0-dev.1/dev.2.
            std::rewind(file);
            unsigned char legacy[3] = {};
            if (fileSize == static_cast<long>(sizeof(legacy)) &&
                std::fread(legacy, sizeof(legacy), 1, file) == 1)
            {
                if (legacy[0] < static_cast<unsigned char>(Theme::Count))
                    state.theme = static_cast<Theme>(legacy[0]);
                state.animations = legacy[1] != 0;
                state.lastApp = legacy[2] < 5 ? legacy[2] : 0;
            }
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

        const DiskState disk = {
            SETTINGS_MAGIC,
            SETTINGS_VERSION,
            static_cast<unsigned char>(state.theme),
            static_cast<unsigned char>(state.animations ? 1 : 0),
            state.lastApp
        };
        if (std::fwrite(&disk, sizeof(disk), 1, file) != 1)
        {
            std::fclose(file);
            return;
        }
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
