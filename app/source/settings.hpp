#pragma once

#include <3ds.h>

namespace Settings
{
    enum class Theme : u8
    {
        Warm = 0,
        Midnight,
        Mint,
        Count
    };

    struct State
    {
        Theme theme;
        bool animations;
        u8 lastApp;
        bool updatePrereleases;
        bool autoCheckUpdates;
    };

    void Load();
    void Save();
    const State& Current();
    Theme NextTheme();
    Theme PreviousTheme();
    const char* ThemeName();
    void SetAnimations(bool enabled);
    void SetLastApp(u8 app);
    void Reset();
    const char* UpdateChannelName();
    void ToggleUpdateChannel();
    void ToggleAutoCheckUpdates();
    bool CheckForUpdates();
    bool UpdateAvailable();
    bool DownloadLatestUpdate();
    const char* UpdateMessage();
    const char* VersionName();
}
