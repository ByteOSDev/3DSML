#pragma once

#include <3ds.h>

namespace Settings
{
    enum class Theme : u8
    {
        Warm = 0,
        Midnight,
        Mint,
        Ocean,
        Sunset,
        Mono,
        Lavender,
        Forest,
        Count
    };

    enum class Layout : u8 { Regular = 0, List, Grid, Count };

    struct State
    {
        Theme theme;
        Layout layout;
        u8 gridRows;
        u8 iconSpacing;
        bool animations;
        u8 lastApp;
        bool updatePrereleases;
        bool autoCheckUpdates;
        bool extensiveErrors;
        u8 moduleThemes[9];
        u8 activeModule;
        u32 storeDownloadLimitMiB;
        u32 storePreviousLimitMiB;
        u32 yacmListingLimit;
    };

    void Load();
    void Save();
    const State& Current();
    Theme NextTheme();
    Theme PreviousTheme();
    const char* ThemeName();
    Layout NextLayout();
    const char* LayoutName();
    void SetLayout(Layout layout);
    void SetGridRows(u8 rows);
    void SetIconSpacing(u8 spacing);
    void SetAnimations(bool enabled);
    void SetLastApp(u8 app);
    void SetActiveModule(u8 module);
    Theme ThemeForModule(u8 module);
    void SetModuleTheme(u8 module, Theme theme);
    void ClearModuleTheme(u8 module);
    const char* ThemeLabel(Theme theme);
    void Reset();
    const char* UpdateChannelName();
    void ToggleUpdateChannel();
    void ToggleAutoCheckUpdates();
    void ToggleExtensiveErrors();
    bool CheckForUpdates();
    bool UpdateAvailable();
    bool DownloadLatestUpdate();
    const char* UpdateFilePath();
    const char* LatestTag();
    bool BackupLumaFiles();
    bool DownloadLumaUpdate();
    bool RestoreLumaBackup();
    void SetStoreDownloadLimitMiB(u32 limit);
    void SetYacmListingLimit(u32 limit);
    const char* UpdateMessage();
    const char* VersionName();
}
