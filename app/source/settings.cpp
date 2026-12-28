#include "settings.hpp"
#include "ui.hpp"
#include "network.hpp"
#include "http_client.hpp"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <sys/stat.h>
#include <dirent.h>
#include <ctime>


namespace
{
    constexpr const char* SETTINGS_PATH = "sdmc:/3ds/3DSML/settings.cfg";
    constexpr u32 SETTINGS_MAGIC = 0x334D4C53;
    constexpr u8 SETTINGS_VERSION = 11;
    constexpr const char* RELEASES_URL =
        "https://api.github.com/repos/ByteOSDev/3DSML/releases?per_page=10";
    constexpr const char* LATEST_STABLE_URL =
        "https://api.github.com/repos/ByteOSDev/3DSML/releases/latest";
    constexpr const char* CURRENT_VERSION = THREEDSML_VERSION;
    struct DiskState
    {
        u32 magic;
        u8 version;
        u8 theme;
        u8 animations;
        u8 lastApp;
        u8 updatePrereleases;
        u8 autoCheckUpdates;
        u8 layout;
        u8 gridRows;
        u8 iconSpacing;
        u8 moduleThemes[9];
        u8 extensiveErrors;
        u32 storeDownloadLimitMiB;
        u32 storePreviousLimitMiB;
        u32 yacmListingLimit;
    };
    struct LegacyDiskStateV10
    {
        u32 magic; u8 version; u8 theme; u8 animations; u8 lastApp;
        u8 updatePrereleases; u8 autoCheckUpdates; u8 layout; u8 gridRows;
        u8 iconSpacing; u8 moduleThemes[9]; u8 extensiveErrors;
        u32 storeDownloadLimitMiB; u32 storePreviousLimitMiB;
        u32 yacmListingLimit;
    };
    struct LegacyDiskStateV9
    {
        u32 magic; u8 version; u8 theme; u8 animations; u8 lastApp;
        u8 updatePrereleases; u8 autoCheckUpdates; u8 layout; u8 gridRows;
        u8 iconSpacing; u8 moduleThemes[9]; u8 extensiveErrors;
        u32 storeDownloadLimitMiB; u32 storePreviousLimitMiB;
    };
    struct LegacyDiskStateV8
    {
        u32 magic; u8 version; u8 theme; u8 animations; u8 lastApp;
        u8 updatePrereleases; u8 autoCheckUpdates; u8 layout; u8 gridRows;
        u8 iconSpacing; u8 moduleThemes[9]; u8 extensiveErrors;
        u32 storeDownloadLimitMiB;
    };
    struct LegacyDiskStateV7
    {
        u32 magic; u8 version; u8 theme; u8 animations; u8 lastApp;
        u8 updatePrereleases; u8 autoCheckUpdates; u8 layout; u8 gridRows;
        u8 iconSpacing; u8 moduleThemes[9]; u8 extensiveErrors;
    };
    struct LegacyDiskStateV6
    {
        u32 magic; u8 version; u8 theme; u8 animations; u8 lastApp;
        u8 updatePrereleases; u8 autoCheckUpdates; u8 layout; u8 gridRows;
        u8 iconSpacing; u8 moduleThemes[9];
    };
    struct LegacyDiskStateV5
    {
        u32 magic; u8 version; u8 theme; u8 animations; u8 lastApp;
        u8 updatePrereleases; u8 autoCheckUpdates; u8 layout; u8 gridRows; u8 iconSpacing;
    };
    struct LegacyDiskStateV4
    {
        u32 magic;
        u8 version;
        u8 theme;
        u8 animations;
        u8 lastApp;
        u8 updatePrereleases;
        u8 autoCheckUpdates;
        u8 layout;
        u8 gridRows;
    };
    struct LegacyDiskStateV3
    {
        u32 magic;
        u8 version;
        u8 theme;
        u8 animations;
        u8 lastApp;
        u8 updatePrereleases;
        u8 autoCheckUpdates;
    };
    struct LegacyDiskStateV2
    {
        u32 magic;
        u8 version;
        u8 theme;
        u8 animations;
        u8 lastApp;
        u8 updatePrereleases;
    };
    struct LegacyDiskStateV1
    {
        u32 magic;
        u8 version;
        u8 theme;
        u8 animations;
        u8 lastApp;
    };
    Settings::State state = { Settings::Theme::Warm, Settings::Layout::Regular, 3, 12, true, 0, false, true, false, {255,255,255,255,255,255,255,255,255}, 0, 0, 32, 0 };
    char updateMessage[1024] = "Not checked";
    char latestTag[32] = {};
    char latestUpdatePath[192] = {};
    bool updateAvailable = false;

}

namespace Settings
{
    void Load()
    {
        state = { Theme::Warm, Layout::Regular, 3, 12, true, 0, false, true, false, {255,255,255,255,255,255,255,255,255}, 0, 0, 32 };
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
            state.lastApp = disk.lastApp < 8 ? disk.lastApp : 0;
            state.updatePrereleases = disk.updatePrereleases != 0;
            state.autoCheckUpdates = disk.autoCheckUpdates != 0;
            if (disk.layout < static_cast<unsigned char>(Layout::Count))
                state.layout = static_cast<Layout>(disk.layout);
            state.gridRows = disk.gridRows >= 1 && disk.gridRows <= 3 ? disk.gridRows : 3;
            state.iconSpacing = disk.iconSpacing == 8 || disk.iconSpacing == 16 ? disk.iconSpacing : 12;
            for (unsigned i = 0; i < 9; ++i) state.moduleThemes[i] = disk.moduleThemes[i] < static_cast<u8>(Theme::Count) || disk.moduleThemes[i] == 255 ? disk.moduleThemes[i] : 255;
            state.extensiveErrors = disk.extensiveErrors != 0;
            state.storeDownloadLimitMiB = disk.storeDownloadLimitMiB <= 4096 ? disk.storeDownloadLimitMiB : 0;
            state.storePreviousLimitMiB = disk.storePreviousLimitMiB >= 1 && disk.storePreviousLimitMiB <= 4096 ? disk.storePreviousLimitMiB : 32;
            state.yacmListingLimit = disk.yacmListingLimit <= 100000 ? disk.yacmListingLimit : 0;
        }
        else
        {
            std::rewind(file);
            LegacyDiskStateV10 legacyV10 = {};
            if (fileSize == static_cast<long>(sizeof(legacyV10)) &&
                std::fread(&legacyV10, sizeof(legacyV10), 1, file) == 1 &&
                legacyV10.magic == SETTINGS_MAGIC && legacyV10.version == 10)
            {
                if (legacyV10.theme < static_cast<u8>(Theme::Count)) state.theme = static_cast<Theme>(legacyV10.theme);
                state.animations = legacyV10.animations != 0;
                state.lastApp = legacyV10.lastApp < 8 ? legacyV10.lastApp : 0;
                state.updatePrereleases = legacyV10.updatePrereleases != 0;
                state.autoCheckUpdates = legacyV10.autoCheckUpdates != 0;
                if (legacyV10.layout < static_cast<u8>(Layout::Count)) state.layout = static_cast<Layout>(legacyV10.layout);
                state.gridRows = legacyV10.gridRows >= 1 && legacyV10.gridRows <= 3 ? legacyV10.gridRows : 3;
                state.iconSpacing = legacyV10.iconSpacing == 8 || legacyV10.iconSpacing == 16 ? legacyV10.iconSpacing : 12;
                for (unsigned i = 0; i < 9; ++i) state.moduleThemes[i] = legacyV10.moduleThemes[i] < static_cast<u8>(Theme::Count) || legacyV10.moduleThemes[i] == 255 ? legacyV10.moduleThemes[i] : 255;
                state.extensiveErrors = false;
                state.storeDownloadLimitMiB = legacyV10.storeDownloadLimitMiB <= 4096 ? legacyV10.storeDownloadLimitMiB : 0;
                state.storePreviousLimitMiB = legacyV10.storePreviousLimitMiB >= 1 && legacyV10.storePreviousLimitMiB <= 4096 ? legacyV10.storePreviousLimitMiB : 32;
                state.yacmListingLimit = legacyV10.yacmListingLimit <= 100000 ? legacyV10.yacmListingLimit : 0;
            }
            else std::rewind(file);
            LegacyDiskStateV9 legacyV9 = {};
            if (fileSize == static_cast<long>(sizeof(legacyV9)) &&
                std::fread(&legacyV9, sizeof(legacyV9), 1, file) == 1 &&
                legacyV9.magic == SETTINGS_MAGIC && legacyV9.version == 9)
            {
                if (legacyV9.theme < static_cast<u8>(Theme::Count)) state.theme = static_cast<Theme>(legacyV9.theme);
                state.animations = legacyV9.animations != 0;
                state.lastApp = legacyV9.lastApp < 8 ? legacyV9.lastApp : 0;
                state.updatePrereleases = legacyV9.updatePrereleases != 0;
                state.autoCheckUpdates = legacyV9.autoCheckUpdates != 0;
                if (legacyV9.layout < static_cast<u8>(Layout::Count)) state.layout = static_cast<Layout>(legacyV9.layout);
                state.gridRows = legacyV9.gridRows >= 1 && legacyV9.gridRows <= 3 ? legacyV9.gridRows : 3;
                state.iconSpacing = legacyV9.iconSpacing == 8 || legacyV9.iconSpacing == 16 ? legacyV9.iconSpacing : 12;
                for (unsigned i = 0; i < 9; ++i) state.moduleThemes[i] = legacyV9.moduleThemes[i] < static_cast<u8>(Theme::Count) || legacyV9.moduleThemes[i] == 255 ? legacyV9.moduleThemes[i] : 255;
                state.extensiveErrors = false;
                state.storeDownloadLimitMiB = legacyV9.storeDownloadLimitMiB <= 4096 ? legacyV9.storeDownloadLimitMiB : 0;
                state.storePreviousLimitMiB = legacyV9.storePreviousLimitMiB >= 1 && legacyV9.storePreviousLimitMiB <= 4096 ? legacyV9.storePreviousLimitMiB : 32;
            }
            else std::rewind(file);
            LegacyDiskStateV8 legacyV8 = {};
            if (fileSize == static_cast<long>(sizeof(legacyV8)) &&
                std::fread(&legacyV8, sizeof(legacyV8), 1, file) == 1 &&
                legacyV8.magic == SETTINGS_MAGIC && legacyV8.version == 8)
            {
                if (legacyV8.theme < static_cast<u8>(Theme::Count)) state.theme = static_cast<Theme>(legacyV8.theme);
                state.animations = legacyV8.animations != 0;
                state.lastApp = legacyV8.lastApp < 8 ? legacyV8.lastApp : 0;
                state.updatePrereleases = legacyV8.updatePrereleases != 0;
                state.autoCheckUpdates = legacyV8.autoCheckUpdates != 0;
                if (legacyV8.layout < static_cast<u8>(Layout::Count)) state.layout = static_cast<Layout>(legacyV8.layout);
                state.gridRows = legacyV8.gridRows >= 1 && legacyV8.gridRows <= 3 ? legacyV8.gridRows : 3;
                state.iconSpacing = legacyV8.iconSpacing == 8 || legacyV8.iconSpacing == 16 ? legacyV8.iconSpacing : 12;
                for (unsigned i = 0; i < 9; ++i) state.moduleThemes[i] = legacyV8.moduleThemes[i] < static_cast<u8>(Theme::Count) || legacyV8.moduleThemes[i] == 255 ? legacyV8.moduleThemes[i] : 255;
                state.extensiveErrors = false;
                state.storeDownloadLimitMiB = legacyV8.storeDownloadLimitMiB <= 4096 ? legacyV8.storeDownloadLimitMiB : 0;
                state.storePreviousLimitMiB = legacyV8.storeDownloadLimitMiB >= 1 && legacyV8.storeDownloadLimitMiB <= 4096 ? legacyV8.storeDownloadLimitMiB : 32;
            }
            else std::rewind(file);
            LegacyDiskStateV7 legacyV7 = {};
            if (fileSize == static_cast<long>(sizeof(legacyV7)) &&
                std::fread(&legacyV7, sizeof(legacyV7), 1, file) == 1 &&
                legacyV7.magic == SETTINGS_MAGIC && legacyV7.version == 7)
            {
                if (legacyV7.theme < static_cast<u8>(Theme::Count)) state.theme = static_cast<Theme>(legacyV7.theme);
                state.animations = legacyV7.animations != 0;
                state.lastApp = legacyV7.lastApp < 8 ? legacyV7.lastApp : 0;
                state.updatePrereleases = legacyV7.updatePrereleases != 0;
                state.autoCheckUpdates = legacyV7.autoCheckUpdates != 0;
                if (legacyV7.layout < static_cast<u8>(Layout::Count)) state.layout = static_cast<Layout>(legacyV7.layout);
                state.gridRows = legacyV7.gridRows >= 1 && legacyV7.gridRows <= 3 ? legacyV7.gridRows : 3;
                state.iconSpacing = legacyV7.iconSpacing == 8 || legacyV7.iconSpacing == 16 ? legacyV7.iconSpacing : 12;
                for (unsigned i = 0; i < 9; ++i) state.moduleThemes[i] = legacyV7.moduleThemes[i] < static_cast<u8>(Theme::Count) || legacyV7.moduleThemes[i] == 255 ? legacyV7.moduleThemes[i] : 255;
                state.extensiveErrors = false;
                state.storeDownloadLimitMiB = 0;
            }
            else std::rewind(file);
            LegacyDiskStateV6 legacyV6 = {};
            if (fileSize == static_cast<long>(sizeof(legacyV6)) &&
                std::fread(&legacyV6, sizeof(legacyV6), 1, file) == 1 &&
                legacyV6.magic == SETTINGS_MAGIC && legacyV6.version == 6)
            {
                if (legacyV6.theme < static_cast<u8>(Theme::Count)) state.theme = static_cast<Theme>(legacyV6.theme);
                state.animations = legacyV6.animations != 0;
                state.lastApp = legacyV6.lastApp < 8 ? legacyV6.lastApp : 0;
                state.updatePrereleases = legacyV6.updatePrereleases != 0;
                state.autoCheckUpdates = legacyV6.autoCheckUpdates != 0;
                if (legacyV6.layout < static_cast<u8>(Layout::Count)) state.layout = static_cast<Layout>(legacyV6.layout);
                state.gridRows = legacyV6.gridRows >= 1 && legacyV6.gridRows <= 3 ? legacyV6.gridRows : 3;
                state.iconSpacing = legacyV6.iconSpacing == 8 || legacyV6.iconSpacing == 16 ? legacyV6.iconSpacing : 12;
                for (unsigned i = 0; i < 9; ++i) state.moduleThemes[i] = legacyV6.moduleThemes[i] < static_cast<u8>(Theme::Count) || legacyV6.moduleThemes[i] == 255 ? legacyV6.moduleThemes[i] : 255;
                state.extensiveErrors = false;
            }
            else std::rewind(file);
            LegacyDiskStateV5 legacyV5 = {};
            if (fileSize == static_cast<long>(sizeof(legacyV5)) && std::fread(&legacyV5, sizeof(legacyV5), 1, file) == 1 && legacyV5.magic == SETTINGS_MAGIC && legacyV5.version == 5)
            {
                if (legacyV5.theme < static_cast<u8>(Theme::Count)) state.theme = static_cast<Theme>(legacyV5.theme);
                state.animations = legacyV5.animations != 0; state.lastApp = legacyV5.lastApp < 8 ? legacyV5.lastApp : 0;
                state.updatePrereleases = legacyV5.updatePrereleases != 0; state.autoCheckUpdates = legacyV5.autoCheckUpdates != 0;
                if (legacyV5.layout < static_cast<u8>(Layout::Count)) state.layout = static_cast<Layout>(legacyV5.layout);
                state.gridRows = legacyV5.gridRows >= 1 && legacyV5.gridRows <= 3 ? legacyV5.gridRows : 3;
                state.iconSpacing = legacyV5.iconSpacing == 8 || legacyV5.iconSpacing == 16 ? legacyV5.iconSpacing : 12;
            }
            else std::rewind(file);
            LegacyDiskStateV4 legacyV4 = {};
            if (fileSize == static_cast<long>(sizeof(legacyV4)) &&
                std::fread(&legacyV4, sizeof(legacyV4), 1, file) == 1 &&
                legacyV4.magic == SETTINGS_MAGIC && legacyV4.version == 4)
            {
                if (legacyV4.theme < static_cast<unsigned char>(Theme::Count))
                    state.theme = static_cast<Theme>(legacyV4.theme);
                state.animations = legacyV4.animations != 0;
                state.lastApp = legacyV4.lastApp < 8 ? legacyV4.lastApp : 0;
                state.updatePrereleases = legacyV4.updatePrereleases != 0;
                state.autoCheckUpdates = legacyV4.autoCheckUpdates != 0;
                if (legacyV4.layout < static_cast<unsigned char>(Layout::Count))
                    state.layout = static_cast<Layout>(legacyV4.layout);
                state.gridRows = legacyV4.gridRows >= 1 && legacyV4.gridRows <= 3 ? legacyV4.gridRows : 3;
            }
            else
                std::rewind(file);
            LegacyDiskStateV3 legacyV3 = {};
            if (fileSize == static_cast<long>(sizeof(legacyV3)) &&
                std::fread(&legacyV3, sizeof(legacyV3), 1, file) == 1 &&
                legacyV3.magic == SETTINGS_MAGIC && legacyV3.version == 3)
            {
                if (legacyV3.theme < static_cast<unsigned char>(Theme::Count))
                    state.theme = static_cast<Theme>(legacyV3.theme);
                state.animations = legacyV3.animations != 0;
                state.lastApp = legacyV3.lastApp < 8 ? legacyV3.lastApp : 0;
                state.updatePrereleases = legacyV3.updatePrereleases != 0;
                state.autoCheckUpdates = legacyV3.autoCheckUpdates != 0;
            }
            else
                std::rewind(file);
            LegacyDiskStateV2 legacyV2 = {};
            if (fileSize == static_cast<long>(sizeof(legacyV2)) &&
                std::fread(&legacyV2, sizeof(legacyV2), 1, file) == 1 &&
                legacyV2.magic == SETTINGS_MAGIC && legacyV2.version == 2)
            {
                if (legacyV2.theme < static_cast<unsigned char>(Theme::Count))
                    state.theme = static_cast<Theme>(legacyV2.theme);
                state.animations = legacyV2.animations != 0;
                state.lastApp = legacyV2.lastApp < 8 ? legacyV2.lastApp : 0;
                state.updatePrereleases = legacyV2.updatePrereleases != 0;
            }
            else
                std::rewind(file);
            LegacyDiskStateV1 legacyDisk = {};
            if (fileSize == static_cast<long>(sizeof(legacyDisk)) &&
                std::fread(&legacyDisk, sizeof(legacyDisk), 1, file) == 1 &&
                legacyDisk.magic == SETTINGS_MAGIC && legacyDisk.version == 1)
            {
                if (legacyDisk.theme < static_cast<unsigned char>(Theme::Count))
                    state.theme = static_cast<Theme>(legacyDisk.theme);
                state.animations = legacyDisk.animations != 0;
                state.lastApp = legacyDisk.lastApp < 8 ? legacyDisk.lastApp : 0;
            }
            // Read the three-byte format used by v0.2.0-dev.1/dev.2.
            else
                std::rewind(file);
            unsigned char legacy[3] = {};
            if (fileSize == static_cast<long>(sizeof(legacy)) &&
                std::fread(legacy, sizeof(legacy), 1, file) == 1)
            {
                if (legacy[0] < static_cast<unsigned char>(Theme::Count))
                    state.theme = static_cast<Theme>(legacy[0]);
                state.animations = legacy[1] != 0;
                state.lastApp = legacy[2] < 9 ? legacy[2] : 0;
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
            state.lastApp,
            static_cast<unsigned char>(state.updatePrereleases ? 1 : 0),
            static_cast<unsigned char>(state.autoCheckUpdates ? 1 : 0),
            static_cast<unsigned char>(state.layout),
            state.gridRows,
            state.iconSpacing,
            { state.moduleThemes[0], state.moduleThemes[1], state.moduleThemes[2], state.moduleThemes[3], state.moduleThemes[4], state.moduleThemes[5], state.moduleThemes[6], state.moduleThemes[7], state.moduleThemes[8] },
            static_cast<unsigned char>(state.extensiveErrors ? 1 : 0),
            state.storeDownloadLimitMiB,
            state.storePreviousLimitMiB,
            state.yacmListingLimit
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
            case Theme::Ocean: return "Ocean";
            case Theme::Sunset: return "Sunset";
            case Theme::Mono: return "Monochrome";
            case Theme::Lavender: return "Lavender";
            case Theme::Forest: return "Forest";
            default: return "Warm";
        }
    }

    Layout NextLayout()
    {
        state.layout = static_cast<Layout>((static_cast<unsigned>(state.layout) + 1) % static_cast<unsigned>(Layout::Count));
        return state.layout;
    }

    const char* LayoutName()
    {
        switch (state.layout)
        {
            case Layout::List: return "List";
            case Layout::Grid: return "Grid";
            default: return "Regular";
        }
    }

    void SetLayout(Layout layout)
    {
        if (static_cast<unsigned>(layout) < static_cast<unsigned>(Layout::Count)) state.layout = layout;
    }

    void SetGridRows(u8 rows)
    {
        state.gridRows = rows < 1 ? 1 : rows > 3 ? 3 : rows;
    }

    void SetIconSpacing(u8 spacing)
    {
        state.iconSpacing = spacing <= 8 ? 8 : spacing >= 16 ? 16 : 12;
    }

    void SetAnimations(bool enabled)
    {
        state.animations = enabled;
    }

    void SetLastApp(u8 app)
    {
        state.lastApp = app < 8 ? app : 0;
    }

    void SetActiveModule(u8 module) { state.activeModule = module < 9 ? module : 0; }
    Theme ThemeForModule(u8 module) { return module < 9 && state.moduleThemes[module] != 255 ? static_cast<Theme>(state.moduleThemes[module]) : state.theme; }
    void SetModuleTheme(u8 module, Theme theme) { if (module < 9 && static_cast<u8>(theme) < static_cast<u8>(Theme::Count)) { state.moduleThemes[module] = static_cast<u8>(theme); Save(); } }
    void ClearModuleTheme(u8 module) { if (module < 9) { state.moduleThemes[module] = 255; Save(); } }
    const char* ThemeLabel(Theme theme)
    {
        switch (theme)
        {
            case Theme::Midnight: return "Midnight";
            case Theme::Mint: return "Mint";
            case Theme::Ocean: return "Ocean";
            case Theme::Sunset: return "Sunset";
            case Theme::Mono: return "Monochrome";
            case Theme::Lavender: return "Lavender";
            case Theme::Forest: return "Forest";
            default: return "Warm";
        }
    }

    void Reset()
    {
        state = { Theme::Warm, Layout::Regular, 3, 12, true, 0, false, true, false, {255,255,255,255,255,255,255,255,255}, 0, 0 };
        Save();
    }

    const char* UpdateChannelName()
    {
        return state.updatePrereleases ? "All builds" : "Stable only";
    }

    void ToggleUpdateChannel()
    {
        state.updatePrereleases = !state.updatePrereleases;
        Save();
    }

    void ToggleAutoCheckUpdates()
    {
        state.autoCheckUpdates = !state.autoCheckUpdates;
        Save();
    }

    void ToggleExtensiveErrors()
    {
        state.extensiveErrors = !state.extensiveErrors;
        Save();
    }

    struct UpdateProgressState { unsigned long long lastBytes=0; u64 lastTime=0; double bytesPerSecond=0.0; };
    struct UpdateScreenOffGuard { bool previous; UpdateScreenOffGuard() : previous(aptIsSleepAllowed()) { aptSetSleepAllowed(false); } ~UpdateScreenOffGuard() { aptSetSleepAllowed(previous); } };

    static void DrawUpdateProgress(u32 downloaded, u32 total, unsigned etaSeconds)
    {
        const UI::Palette& colors = UI::Colors();
        const float stereoDepth = osGet3DSliderState() * 1.5f;
        gfxSet3D(stereoDepth > 0.0f);
        UI::BeginFrame();
        C2D_TargetClear(UI::TopTarget(), colors.background);
        C2D_TargetClear(UI::TopRightTarget(), colors.background);
        C2D_SceneBegin(UI::TopTarget());
        UI::SetStereoOffset(-stereoDepth);
        UI::DrawStatusBar();
        UI::DrawText("System updater", 18, 52, 0.82f, colors.ink);
        UI::DrawText("Downloading update package", 18, 91, 0.48f, colors.muted);
        C2D_SceneBegin(UI::TopRightTarget());
        UI::SetStereoOffset(stereoDepth);
        UI::DrawStatusBar();
        UI::DrawText("System updater", 18, 52, 0.82f, colors.ink);
        UI::DrawText("Downloading update package", 18, 91, 0.48f, colors.muted);
        C2D_TargetClear(UI::BottomTarget(), colors.background);
        C2D_SceneBegin(UI::BottomTarget());
        UI::SetStereoOffset(0.0f);
        UI::FillRect(18, 82, 284, 16, colors.line);
        float fraction = total ? static_cast<float>(downloaded) /
            static_cast<float>(total) : 0.0f;
        if (fraction < 0.0f) fraction = 0.0f;
        if (fraction > 1.0f) fraction = 1.0f;
        UI::FillRect(18, 82, 284.0f * fraction, 16, colors.accent);
        char progressText[64] = {};
        if (total)
            std::snprintf(progressText, sizeof(progressText), "%lu / %lu KB",
                static_cast<unsigned long>(downloaded / 1024),
                static_cast<unsigned long>(total / 1024));
        else
            std::snprintf(progressText, sizeof(progressText), "%lu KB",
                static_cast<unsigned long>(downloaded / 1024));
        UI::DrawCenteredText(progressText, 160, 116, 0.46f, colors.ink);
        char etaText[64] = {};
        if (total && etaSeconds < 86400) std::snprintf(etaText, sizeof(etaText), "Approx. %u:%02u remaining", etaSeconds / 60, etaSeconds % 60);
        else std::snprintf(etaText, sizeof(etaText), total ? "Estimating remaining time..." : "Waiting for server size...");
        UI::DrawText(etaText, 18, 154, 0.40f, colors.muted);
        UI::DrawText("Close lid to turn screens off | Hold B to cancel", 18, 180, 0.34f, colors.accentDark);
        UI::SetStereoOffset(0.0f);
        UI::EndFrame();
    }

    struct ReleaseBuffer
    {
        char* data;
        unsigned capacity;
        unsigned length;
    };

    static bool AppendReleaseData(void* opaque, const u8* data, std::size_t size)
    {
        ReleaseBuffer* buffer = static_cast<ReleaseBuffer*>(opaque);
        if (!buffer || size > buffer->capacity - 1 - buffer->length)
            return false;
        std::memcpy(buffer->data + buffer->length, data, size);
        buffer->length += static_cast<unsigned>(size);
        buffer->data[buffer->length] = 0;
        return true;
    }

    static bool ReadReleases(char* response, unsigned capacity, const char* url)
    {
        if (!response || capacity < 2)
            return false;
        response[0] = 0;
        ReleaseBuffer buffer = { response, capacity, 0 };
        HttpClient::Diagnostics diagnostics = {};
        if (!HttpClient::Get(url, "3DSML updater", capacity - 1,
            AppendReleaseData, &buffer, &diagnostics))
        {
            HttpClient::FormatError(updateMessage, sizeof(updateMessage),
                diagnostics, state.extensiveErrors);
            return false;
        }
        return buffer.length > 0;
    }

    static bool NormalizeVersion(const char* input, char* output, size_t capacity);
    static int CompareVersions(const char* left, const char* right);

    static bool FindRelease(const char* response, char* tag, unsigned tagCapacity)
    {
        if (!response || !tag || tagCapacity < 2)
            return false;

        char bestTag[48] = {};
        char bestVersion[48] = {};
        bool haveBest = false;
        const char* cursor = response;

        // GitHub's releases endpoint is not guaranteed to return releases in
        // semantic-version order. Inspect every returned release and select
        // the newest eligible version instead of trusting the first entry.
        while ((cursor = std::strstr(cursor, "\"tag_name\"")) != nullptr)
        {
            const char* colon = std::strchr(cursor, ':');
            if (!colon)
                break;
            const char* value = colon + 1;
            while (*value == ' ' || *value == '\t' || *value == '\r' || *value == '\n')
                ++value;
            if (*value != '"')
            {
                cursor = colon + 1;
                continue;
            }

            const char* end = std::strchr(value + 1, '"');
            if (!end)
                break;
            const char* nextTag = std::strstr(end + 1, "\"tag_name\"");
            const char* prereleaseKey = std::strstr(end + 1, "\"prerelease\"");
            bool prerelease = false;
            if (prereleaseKey && (!nextTag || prereleaseKey < nextTag))
            {
                const char* prereleaseColon = std::strchr(prereleaseKey, ':');
                if (prereleaseColon && (!nextTag || prereleaseColon < nextTag))
                {
                    const char* prereleaseValue = prereleaseColon + 1;
                    while (*prereleaseValue == ' ' || *prereleaseValue == '\t' ||
                        *prereleaseValue == '\r' || *prereleaseValue == '\n')
                        ++prereleaseValue;
                    prerelease = std::strncmp(prereleaseValue, "true", 4) == 0;
                }
            }

            if (state.updatePrereleases || !prerelease)
            {
                char candidateTag[48] = {};
                const size_t length = static_cast<size_t>(end - (value + 1));
                const size_t copy = length < sizeof(candidateTag) - 1 ?
                    length : sizeof(candidateTag) - 1;
                std::memcpy(candidateTag, value + 1, copy);
                candidateTag[copy] = '\0';

                char candidateVersion[48] = {};
                const bool candidateParsed = NormalizeVersion(candidateTag,
                    candidateVersion, sizeof(candidateVersion));
                if (!haveBest)
                {
                    std::snprintf(bestTag, sizeof(bestTag), "%s", candidateTag);
                    if (candidateParsed)
                        std::snprintf(bestVersion, sizeof(bestVersion), "%s", candidateVersion);
                    haveBest = true;
                }
                else if (candidateParsed &&
                    (!bestVersion[0] || CompareVersions(candidateVersion, bestVersion) > 0))
                {
                    std::snprintf(bestTag, sizeof(bestTag), "%s", candidateTag);
                    std::snprintf(bestVersion, sizeof(bestVersion), "%s", candidateVersion);
                }
            }
            cursor = end + 1;
        }

        if (!haveBest)
            return false;
        std::snprintf(tag, tagCapacity, "%s", bestTag);
        return tag[0] != '\0';
    }

    // Accept both the conventional SemVer-style tags (v0.3.0-beta.2)
    // and the compact project tags (b0.3_2). The compact form omits the
    // patch number, so b0.3_2 is normalized to 0.3.0-beta.2.
    static bool NormalizeVersion(const char* input, char* output, size_t capacity)
    {
        if (!input || !*input || !output || capacity == 0)
            return false;

        if (input[0] == 'b')
        {
            unsigned major = 0, minor = 0, patch = 0, beta = 0;
            int consumed = 0;
            if (std::sscanf(input, "b%u.%u_%u%n", &major, &minor, &beta, &consumed) == 3 &&
                input[consumed] == '\0')
            {
                std::snprintf(output, capacity, "%u.%u.0-beta.%u", major, minor, beta);
                return true;
            }
            consumed = 0;
            if (std::sscanf(input, "b%u.%u.%u_%u%n", &major, &minor, &patch, &beta,
                &consumed) == 4 && input[consumed] == '\0')
            {
                std::snprintf(output, capacity, "%u.%u.%u-beta.%u",
                    major, minor, patch, beta);
                return true;
            }
            return false;
        }

        if (input[0] == 'v')
            ++input;
        const int written = std::snprintf(output, capacity, "%s", input);
        return written > 0 && static_cast<size_t>(written) < capacity;
    }

    static int CompareVersions(const char* left, const char* right)
    {
        unsigned leftMajor = 0, leftMinor = 0, leftPatch = 0, leftBeta = 0;
        unsigned rightMajor = 0, rightMinor = 0, rightPatch = 0, rightBeta = 0;
        int leftConsumed = 0, rightConsumed = 0;
        const bool leftPre = std::sscanf(left, "%u.%u.%u-beta.%u%n",
            &leftMajor, &leftMinor, &leftPatch, &leftBeta, &leftConsumed) == 4 &&
            left[leftConsumed] == '\0';
        const bool rightPre = std::sscanf(right, "%u.%u.%u-beta.%u%n",
            &rightMajor, &rightMinor, &rightPatch, &rightBeta, &rightConsumed) == 4 &&
            right[rightConsumed] == '\0';
        if (!leftPre && (std::sscanf(left, "%u.%u.%u%n",
            &leftMajor, &leftMinor, &leftPatch, &leftConsumed) != 3 ||
            left[leftConsumed] != '\0'))
            return std::strcmp(left, right) == 0 ? 0 : 1;
        if (!rightPre && (std::sscanf(right, "%u.%u.%u%n",
            &rightMajor, &rightMinor, &rightPatch, &rightConsumed) != 3 ||
            right[rightConsumed] != '\0'))
            return std::strcmp(left, right) == 0 ? 0 : 1;
        if (leftMajor != rightMajor) return leftMajor > rightMajor ? 1 : -1;
        if (leftMinor != rightMinor) return leftMinor > rightMinor ? 1 : -1;
        if (leftPatch != rightPatch) return leftPatch > rightPatch ? 1 : -1;
        if (leftPre != rightPre) return leftPre ? -1 : 1;
        if (leftPre && leftBeta != rightBeta) return leftBeta > rightBeta ? 1 : -1;
        return 0;
    }

    bool CheckForUpdates()
    {
        static char response[65536] = {};
        std::memset(response, 0, sizeof(response));
        std::memset(latestTag, 0, sizeof(latestTag));
        updateAvailable = false;
        if (!ReadReleases(response, sizeof(response), state.updatePrereleases ? RELEASES_URL : LATEST_STABLE_URL))
            return false;
        if (!FindRelease(response, latestTag, sizeof(latestTag)))
        {
            std::snprintf(updateMessage, sizeof(updateMessage), state.updatePrereleases ?
                "No GitHub releases found" : "No stable release found");
            return false;
        }
        char normalizedLatest[48] = {};
        char normalizedCurrent[48] = {};
        const bool latestParsed = NormalizeVersion(latestTag, normalizedLatest,
            sizeof(normalizedLatest));
        const bool currentParsed = NormalizeVersion(CURRENT_VERSION, normalizedCurrent,
            sizeof(normalizedCurrent));
        int versionComparison = 0;
        if (latestParsed && currentParsed)
        {
            versionComparison = CompareVersions(normalizedLatest, normalizedCurrent);
            updateAvailable = versionComparison > 0;
        }
        else
        {
            char currentTag[40] = {};
            std::snprintf(currentTag, sizeof(currentTag), "v%s", CURRENT_VERSION);
            updateAvailable = std::strcmp(latestTag, currentTag) != 0 &&
                std::strcmp(latestTag, CURRENT_VERSION) != 0;
        }
        if (!updateAvailable && versionComparison < 0)
            std::snprintf(updateMessage, sizeof(updateMessage),
                "Current build is newer than selected channel");
        else if (!updateAvailable)
            std::snprintf(updateMessage, sizeof(updateMessage),
                "Latest: %s (current)", latestTag);
        else
            std::snprintf(updateMessage, sizeof(updateMessage), "Available: %s", latestTag);
        return true;
    }

    bool UpdateAvailable()
    {
        return updateAvailable;
    }

    struct UpdateFileSink
    {
        FILE* file;
        u32 downloaded;
        bool writeFailed;
        bool cancelled;
        UpdateProgressState progress;
    };

    static bool WriteUpdateFile(void* opaque, const u8* data, std::size_t size)
    {
        UpdateFileSink* sink = static_cast<UpdateFileSink*>(opaque);
        if (!sink || !sink->file || std::fwrite(data, 1, size, sink->file) != size)
        {
            if (sink) sink->writeFailed = true;
            return false;
        }
        sink->downloaded += static_cast<u32>(size);
        return true;
    }

    static bool UpdateTransferProgress(void* opaque, unsigned long long downloaded, unsigned long long total)
    {
        UpdateFileSink* sink = static_cast<UpdateFileSink*>(opaque);
        if (!sink) return false;
        hidScanInput();
        if (hidKeysHeld() & KEY_B) { sink->cancelled = true; return false; }
        const u64 now = osGetTime();
        if (now - sink->progress.lastTime >= 500 || (total && downloaded >= total))
        {
            if (sink->progress.lastTime && now > sink->progress.lastTime && downloaded > sink->progress.lastBytes)
            {
                const double instant = static_cast<double>(downloaded - sink->progress.lastBytes) * 1000.0 / static_cast<double>(now - sink->progress.lastTime);
                sink->progress.bytesPerSecond = sink->progress.bytesPerSecond > 0.0 ? sink->progress.bytesPerSecond * 0.65 + instant * 0.35 : instant;
            }
            sink->progress.lastBytes = downloaded; sink->progress.lastTime = now;
            unsigned eta = 86400;
            if (total > downloaded && sink->progress.bytesPerSecond > 1.0) eta = static_cast<unsigned>((total - downloaded) / sink->progress.bytesPerSecond);
            DrawUpdateProgress(static_cast<u32>(downloaded), total > 0 ? static_cast<u32>(total) : 0, eta);
        }
        return true;
    }

    bool DownloadLatestUpdate()
    {
        if (latestTag[0] == 0 && !CheckForUpdates())
            return false;

        mkdir("sdmc:/3ds/3DSML", 0777);
        mkdir("sdmc:/3ds/3DSML/updates", 0777);
        char url[192] = {};
        char path[192] = {};
        char temporaryPath[208] = {};
        char assetVersion[32] = {};
        std::snprintf(assetVersion, sizeof(assetVersion), "%s", latestTag);
        for (char* cursor = assetVersion; *cursor; ++cursor)
            if (*cursor == '_') *cursor = '-';
        std::snprintf(url, sizeof(url),
            "https://github.com/ByteOSDev/3DSML/releases/download/%s/3DSML_%s.cia",
            latestTag, assetVersion);
        std::snprintf(path, sizeof(path), "sdmc:/3ds/3DSML/updates/3DSML-%s.cia", latestTag);
        std::snprintf(temporaryPath, sizeof(temporaryPath), "%s.part", path);

        FILE* file = std::fopen(temporaryPath, "wb");
        if (!file)
        {
            std::snprintf(updateMessage, sizeof(updateMessage), "Cannot create update file on SD");
            return false;
        }
        UpdateFileSink sink = { file, 0, false, false, {} };
        HttpClient::Diagnostics diagnostics = {};
        bool requestOk = false;
        {
            UpdateScreenOffGuard screenOff;
            const bool previousHome = aptIsHomeAllowed();
            aptSetHomeAllowed(false);
            requestOk = HttpClient::Get(url, "3DSML updater",
                16UL * 1024UL * 1024UL, WriteUpdateFile, &sink, &diagnostics,
                UpdateTransferProgress, &sink);
            aptSetHomeAllowed(previousHome);
        }
        if (std::fclose(file) != 0)
            sink.writeFailed = true;

        bool success = requestOk && !sink.writeFailed && sink.downloaded > 0;
        if (success)
        {
            std::remove(path);
            success = std::rename(temporaryPath, path) == 0;
        }
        if (!success)
            std::remove(temporaryPath);

        if (success)
        {
            std::snprintf(latestUpdatePath, sizeof(latestUpdatePath), "%s", path);
            std::snprintf(updateMessage, sizeof(updateMessage), "CIA downloaded; ready to install");
        }
        else if (sink.cancelled)
            std::snprintf(updateMessage, sizeof(updateMessage), "Update download cancelled; partial file removed");
        else if (sink.writeFailed)
            std::snprintf(updateMessage, sizeof(updateMessage), "SD card write failed; partial file removed");
        else
            HttpClient::FormatError(updateMessage, sizeof(updateMessage),
                diagnostics, state.extensiveErrors);
        return success;
    }

    const char* UpdateFilePath() { return latestUpdatePath; }
    const char* LatestTag() { return latestTag; }

    void SetStoreDownloadLimitMiB(u32 limit)
    {
        // Zero means unlimited. A finite value is stored in MiB.
        if (limit > 0)
        {
            state.storeDownloadLimitMiB = limit > 4096 ? 4096 : limit;
            state.storePreviousLimitMiB = state.storeDownloadLimitMiB;
        }
        else state.storeDownloadLimitMiB = 0;
        Save();
    }

    static bool CopyFileChecked(const char* source, const char* destination)
    {
        FILE* input = std::fopen(source, "rb");
        if (!input) return false;
        FILE* output = std::fopen(destination, "wb");
        if (!output) { std::fclose(input); return false; }
        unsigned char buffer[16384];
        bool ok = true;
        size_t count = 0;
        while ((count = std::fread(buffer, 1, sizeof(buffer), input)) > 0)
            if (std::fwrite(buffer, 1, count, output) != count) { ok = false; break; }
        if (std::ferror(input)) ok = false;
        if (std::fclose(input) != 0) ok = false;
        if (std::fclose(output) != 0) ok = false;
        if (!ok) std::remove(destination);
        return ok;
    }

    static bool EnsureDirectory(const char* path)
    {
        struct stat info = {};
        if (stat(path, &info) == 0) return S_ISDIR(info.st_mode);
        return mkdir(path, 0777) == 0;
    }

    static bool CopyDirectoryTree(const char* source, const char* destination, unsigned depth)
    {
        if (depth > 12) return false;
        DIR* directory = opendir(source);
        if (!directory) return false;
        if (!EnsureDirectory(destination)) { closedir(directory); return false; }
        bool ok = true;
        struct dirent* item = nullptr;
        while (ok && (item = readdir(directory)) != nullptr)
        {
            if (!std::strcmp(item->d_name, ".") || !std::strcmp(item->d_name, ".."))
                continue;
            char from[384] = {}, to[384] = {};
            if (std::snprintf(from, sizeof(from), "%s/%s", source, item->d_name) >= (int)sizeof(from) ||
                std::snprintf(to, sizeof(to), "%s/%s", destination, item->d_name) >= (int)sizeof(to))
            { ok = false; break; }
            struct stat info = {};
            if (stat(from, &info) != 0) { ok = false; break; }
            if (S_ISDIR(info.st_mode))
                ok = CopyDirectoryTree(from, to, depth + 1);
            else if (S_ISREG(info.st_mode))
            {
                ok = CopyFileChecked(from, to);
                if (ok)
                {
                    struct stat copied = {};
                    ok = stat(to, &copied) == 0 && S_ISREG(copied.st_mode) &&
                        copied.st_size == info.st_size;
                }
            }
        }
        closedir(directory);
        return ok;
    }

    static bool CopyOptionalLumaFile(const char* source, const char* destination, bool* copied)
    {
        struct stat info = {};
        if (stat(source, &info) != 0) return true;
        if (!S_ISREG(info.st_mode)) return false;
        if (!CopyFileChecked(source, destination)) return false;
        struct stat result = {};
        if (stat(destination, &result) != 0 || result.st_size != info.st_size) return false;
        *copied = true;
        return true;
    }

    bool BackupLumaFiles()
    {
        const char* backupRoot = "sdmc:/3ds/3DSML/luma_full_backups";
        EnsureDirectory("sdmc:/3ds");
        EnsureDirectory("sdmc:/3ds/3DSML");
        if (!EnsureDirectory(backupRoot))
        {
            std::snprintf(updateMessage, sizeof(updateMessage), "Cannot create full Luma backup folder");
            return false;
        }
        std::time_t now = std::time(nullptr);
        std::tm* local = std::localtime(&now);
        char timestamp[32] = {};
        if (!local || !std::strftime(timestamp, sizeof(timestamp), "%Y-%m-%d_%H-%M-%S", local))
        {
            std::snprintf(updateMessage, sizeof(updateMessage), "System date unavailable; backup not created");
            return false;
        }
        char backupDirectory[224] = {};
        bool available = false;
        for (unsigned suffix = 0; suffix < 100; ++suffix)
        {
            if (suffix == 0)
                std::snprintf(backupDirectory, sizeof(backupDirectory), "%s/%s", backupRoot, timestamp);
            else
                std::snprintf(backupDirectory, sizeof(backupDirectory), "%s/%s_%02u", backupRoot, timestamp, suffix);
            struct stat info = {};
            if (stat(backupDirectory, &info) != 0) { available = true; break; }
        }
        if (!available || mkdir(backupDirectory, 0777) != 0)
        {
            std::snprintf(updateMessage, sizeof(updateMessage), "Cannot create unique backup folder");
            return false;
        }

        char incomplete[256] = {};
        std::snprintf(incomplete, sizeof(incomplete), "%s/.incomplete", backupDirectory);
        FILE* marker = std::fopen(incomplete, "wb");
        if (!marker)
        {
            std::snprintf(updateMessage, sizeof(updateMessage), "Cannot mark backup as incomplete");
            return false;
        }
        std::fclose(marker);

        bool copiedAnything = false;
        char source[256] = {}, destination[384] = {};
        std::snprintf(source, sizeof(source), "sdmc:/luma");
        std::snprintf(destination, sizeof(destination), "%s/luma", backupDirectory);
        struct stat lumaInfo = {};
        bool ok = true;
        if (stat(source, &lumaInfo) == 0)
        {
            if (!S_ISDIR(lumaInfo.st_mode)) ok = false;
            else { ok = CopyDirectoryTree(source, destination, 0); copiedAnything = ok; }
        }

        if (ok)
        {
            std::snprintf(destination, sizeof(destination), "%s/boot.firm", backupDirectory);
            ok = CopyOptionalLumaFile("sdmc:/boot.firm", destination, &copiedAnything);
            if (ok)
            {
                std::snprintf(destination, sizeof(destination), "%s/config", backupDirectory);
                if (stat("sdmc:/config/ssl/cacert.pem", &lumaInfo) == 0)
                {
                    ok = EnsureDirectory(destination);
                    std::snprintf(destination, sizeof(destination), "%s/config/ssl", backupDirectory);
                    if (ok) ok = EnsureDirectory(destination);
                    std::snprintf(destination, sizeof(destination), "%s/config/ssl/cacert.pem", backupDirectory);
                    if (ok) ok = CopyOptionalLumaFile("sdmc:/config/ssl/cacert.pem", destination, &copiedAnything);
                }
            }
        }

        if (!ok || !copiedAnything)
        {
            std::snprintf(updateMessage, sizeof(updateMessage), "%s",
                !copiedAnything ? "No Luma files found to back up" : "Backup copy failed; incomplete backup retained");
            return false;
        }
        std::remove(incomplete);
        std::snprintf(updateMessage, sizeof(updateMessage), "Full Luma backup saved: %s", std::strrchr(backupDirectory, '/') + 1);
        return true;
    }

    static bool HasFirmHeader(const char* path)
    {
        FILE* file = std::fopen(path, "rb");
        if (!file) return false;
        char magic[4] = {};
        const bool valid = std::fread(magic, 1, sizeof(magic), file) == sizeof(magic) &&
            std::memcmp(magic, "FIRM", 4) == 0;
        std::fclose(file);
        return valid;
    }

    bool DownloadLumaUpdate()
    {
        constexpr const char* url = "https://github.com/LumaTeam/Luma3DS/releases/latest/download/boot.firm";
        mkdir("sdmc:/3ds", 0777);
        mkdir("sdmc:/3ds/3DSML", 0777);
        mkdir("sdmc:/3ds/3DSML/updates", 0777);
        mkdir("sdmc:/3ds/3DSML/luma_backups", 0777);
        const char* temporary = "sdmc:/boot.firm.3dsml-part";
        const char* target = "sdmc:/boot.firm";
        char backupDirectory[192] = {};
        char backupPath[224] = {};
        char rollbackPath[96] = "sdmc:/boot.firm.3dsml-rollback";
        FILE* file = std::fopen(temporary, "wb");
        if (!file) { std::snprintf(updateMessage, sizeof(updateMessage), "Cannot create Luma update file"); return false; }
        UpdateFileSink sink = { file, 0, false, false, {} };
        HttpClient::Diagnostics diagnostics = {};
        bool requestOk = false;
        {
            UpdateScreenOffGuard screenOff;
            const bool previousHome = aptIsHomeAllowed();
            aptSetHomeAllowed(false);
            requestOk = HttpClient::Get(url, "3DSML Luma updater", 4UL * 1024UL * 1024UL,
                WriteUpdateFile, &sink, &diagnostics, UpdateTransferProgress, &sink);
            aptSetHomeAllowed(previousHome);
        }
        if (std::fclose(file) != 0) sink.writeFailed = true;
        const bool valid = requestOk && !sink.writeFailed && sink.downloaded >= 256 &&
            HasFirmHeader(temporary);
        if (!valid)
        {
            std::remove(temporary);
            if (sink.cancelled) std::snprintf(updateMessage, sizeof(updateMessage), "Luma update cancelled; original boot.firm unchanged");
            else if (sink.writeFailed) std::snprintf(updateMessage, sizeof(updateMessage), "SD write failed; original boot.firm unchanged");
            else if (requestOk) std::snprintf(updateMessage, sizeof(updateMessage), "Downloaded file failed FIRM validation; original unchanged");
            else HttpClient::FormatError(updateMessage, sizeof(updateMessage), diagnostics, state.extensiveErrors);
            return false;
        }

        struct stat existing = {};
        if (stat(target, &existing) == 0)
        {
            std::time_t now = std::time(nullptr);
            std::tm* local = std::localtime(&now);
            char timestamp[32] = {};
            if (!local || !std::strftime(timestamp, sizeof(timestamp), "%Y-%m-%d_%H-%M-%S", local))
            {
                std::remove(temporary);
                std::snprintf(updateMessage, sizeof(updateMessage), "Could not read system date; backup not created");
                return false;
            }
            std::snprintf(backupDirectory, sizeof(backupDirectory),
                "sdmc:/3ds/3DSML/luma_backups/%s", timestamp);
            // Avoid overwriting a backup if two updates happen in the same second.
            struct stat backupInfo = {};
            if (stat(backupDirectory, &backupInfo) == 0)
            {
                std::remove(temporary);
                std::snprintf(updateMessage, sizeof(updateMessage), "A backup already exists for this timestamp; try again in a moment");
                return false;
            }
            if (mkdir(backupDirectory, 0777) != 0)
            {
                std::remove(temporary);
                std::snprintf(updateMessage, sizeof(updateMessage), "Could not create Luma backup folder; update not installed");
                return false;
            }
            std::snprintf(backupPath, sizeof(backupPath), "%s/boot.firm", backupDirectory);
            if (!CopyFileChecked(target, backupPath) || !HasFirmHeader(backupPath))
            {
                std::remove(backupPath);
                std::remove(temporary);
                std::snprintf(updateMessage, sizeof(updateMessage), "Could not verify boot.firm backup; update not installed");
                return false;
            }
            struct stat rollbackInfo = {};
            if (stat(rollbackPath, &rollbackInfo) == 0)
            {
                std::remove(temporary);
                std::snprintf(updateMessage, sizeof(updateMessage), "A previous recovery file exists; move it before updating");
                return false;
            }
            if (std::rename(target, rollbackPath) != 0)
            {
                std::remove(temporary);
                std::snprintf(updateMessage, sizeof(updateMessage), "Could not stage current boot.firm; update not installed");
                return false;
            }
            if (std::rename(temporary, target) != 0)
            {
                std::rename(rollbackPath, target);
                std::remove(temporary);
                std::snprintf(updateMessage, sizeof(updateMessage), "Could not install new boot.firm; original restored");
                return false;
            }
            std::remove(rollbackPath);
            std::snprintf(updateMessage, sizeof(updateMessage), "Luma updated. Backup saved in luma_backups/%s", timestamp);
            return true;
        }
        if (std::rename(temporary, target) != 0)
        {
            std::remove(temporary);
            std::snprintf(updateMessage, sizeof(updateMessage), "Could not install new boot.firm");
            return false;
        }
        std::snprintf(updateMessage, sizeof(updateMessage), "Luma updated; no previous SD boot.firm existed to back up");
        return true;
    }

    bool RestoreLumaBackup()
    {
        const char* root = "sdmc:/3ds/3DSML/luma_backups";
        DIR* directory = opendir(root);
        if (!directory)
        {
            std::snprintf(updateMessage, sizeof(updateMessage), "No Luma backup folders found");
            return false;
        }
        char newest[32] = {};
        struct dirent* item = nullptr;
        while ((item = readdir(directory)) != nullptr)
        {
            if (std::strlen(item->d_name) != 19) continue;
            if (item->d_name[4] != '-' || item->d_name[7] != '-' ||
                item->d_name[10] != '_' || item->d_name[13] != '-' ||
                item->d_name[16] != '-') continue;
            char candidatePath[224] = {};
            std::snprintf(candidatePath, sizeof(candidatePath), "%s/%s/boot.firm", root, item->d_name);
            if (std::strcmp(item->d_name, newest) > 0 && HasFirmHeader(candidatePath))
                std::snprintf(newest, sizeof(newest), "%s", item->d_name);
        }
        closedir(directory);
        if (!newest[0])
        {
            std::snprintf(updateMessage, sizeof(updateMessage), "No valid timestamped Luma backups found");
            return false;
        }
        char backupPath[224] = {};
        std::snprintf(backupPath, sizeof(backupPath), "%s/%s/boot.firm", root, newest);
        const char* temporary = "sdmc:/boot.firm.3dsml-restore";
        const char* target = "sdmc:/boot.firm";
        const char* oldPath = "sdmc:/boot.firm.3dsml-restore-old";
        struct stat oldInfo = {};
        if (stat(oldPath, &oldInfo) == 0)
        {
            std::snprintf(updateMessage, sizeof(updateMessage), "A previous restore recovery file exists; resolve it first");
            return false;
        }
        if (!CopyFileChecked(backupPath, temporary) || !HasFirmHeader(temporary))
        {
            std::remove(temporary);
            std::snprintf(updateMessage, sizeof(updateMessage), "Could not copy or validate selected backup");
            return false;
        }
        struct stat targetInfo = {};
        const bool hadTarget = stat(target, &targetInfo) == 0;
        if (hadTarget && std::rename(target, oldPath) != 0)
        {
            std::remove(temporary);
            std::snprintf(updateMessage, sizeof(updateMessage), "Could not preserve current boot.firm; restore cancelled");
            return false;
        }
        if (std::rename(temporary, target) != 0)
        {
            if (hadTarget) std::rename(oldPath, target);
            std::remove(temporary);
            std::snprintf(updateMessage, sizeof(updateMessage), "Restore failed; previous boot.firm restored");
            return false;
        }
        if (hadTarget) std::remove(oldPath);
        std::snprintf(updateMessage, sizeof(updateMessage), "Restored boot.firm from %s", newest);
        return true;
    }

    void SetYacmListingLimit(u32 limit)
    {
        state.yacmListingLimit = limit > 100000 ? 100000 : limit;
        Save();
    }

    const char* UpdateMessage()
    {
        return updateMessage;
    }

    const char* VersionName()
    {
        return CURRENT_VERSION;
    }
}
