#pragma once

#include <3ds.h>
#include <opendsp.h>
#include <sys/stat.h>
#include <cstdio>

namespace AudioBackend
{
    enum class Mode : u8 { Disabled = 0, OpenDSP, FirmwareDump };

    struct Preferences
    {
        u32 magic;
        u8 mode;
        u8 dontShowAgain;
        u8 reserved[2];
    };

    constexpr u32 PREFERENCES_MAGIC = 0x33415344; // "DSA3"
    constexpr const char* PREFERENCES_PATH = "sdmc:/3ds/3dsml_audio.cfg";

    inline Mode selectedMode = Mode::Disabled;
    inline Mode preferredMode = Mode::OpenDSP;
    inline bool dontShowAgain = false;
    inline bool preferencesLoaded = false;
    inline bool initialized = false;

    inline bool FirmwareDumpExists()
    {
        struct stat info = {};
        return stat("sdmc:/3ds/dspfirm.cdc", &info) == 0 &&
            S_ISREG(info.st_mode) && info.st_size > 0;
    }

    inline void LoadPreferences()
    {
        FILE* file = std::fopen(PREFERENCES_PATH, "rb");
        if (!file) return;
        Preferences prefs = {};
        const bool valid = std::fread(&prefs, sizeof(prefs), 1, file) == 1;
        std::fclose(file);
        if (!valid || prefs.magic != PREFERENCES_MAGIC || prefs.mode > 2) return;
        preferredMode = static_cast<Mode>(prefs.mode);
        dontShowAgain = prefs.dontShowAgain != 0;
        preferencesLoaded = true;
    }

    inline void SavePreferences()
    {
        mkdir("sdmc:/3ds", 0777);
        Preferences prefs = { PREFERENCES_MAGIC, static_cast<u8>(preferredMode),
            static_cast<u8>(dontShowAgain), {0, 0} };
        FILE* file = std::fopen(PREFERENCES_PATH, "wb");
        if (!file) return;
        std::fwrite(&prefs, sizeof(prefs), 1, file);
        std::fclose(file);
    }

    inline void SetMode(Mode mode, bool save = true)
    {
        selectedMode = mode;
        preferredMode = mode;
        preferencesLoaded = true;
        if (save) SavePreferences();
    }

    inline void SetPreferredMode(Mode mode)
    {
        preferredMode = mode;
        preferencesLoaded = true;
        SavePreferences();
    }

    inline Mode GetMode() { return selectedMode; }
    inline Mode PreferredMode() { return preferredMode; }
    inline bool DontShowAgain() { return dontShowAgain; }
    inline void SetDontShowAgain(bool value)
    {
        dontShowAgain = value;
        SavePreferences();
    }

    inline bool ShouldShowBootPrompt()
    {
        if (!preferencesLoaded) return true;
        if (preferredMode == Mode::OpenDSP && !dontShowAgain)
            return false; // OpenDSP is the seamless default once selected.
        if (preferredMode == Mode::FirmwareDump && FirmwareDumpExists())
            return false; // Automatically use the dump once it appears.
        return !dontShowAgain;
    }

    inline bool Initialize()
    {
        if (initialized) return true;
        if (selectedMode == Mode::Disabled) return false;
        const Result result = selectedMode == Mode::OpenDSP ? opendspInit() : ndspInit();
        initialized = R_SUCCEEDED(result);
        return initialized;
    }

    inline void Shutdown()
    {
        if (!initialized) return;
        if (selectedMode == Mode::OpenDSP) opendspExit();
        else if (selectedMode == Mode::FirmwareDump) ndspExit();
        initialized = false;
    }
}
