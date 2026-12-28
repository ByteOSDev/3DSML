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

    // OpenDSP currently faults while reading its DSP mailbox on this Original 3DS.
    // Only allow it on New 3DS until Old 3DS compatibility is verified upstream.
    inline bool OpenDSPSupported()
    {
        bool isNew3DS = false;
        return R_SUCCEEDED(APT_CheckNew3DS(&isNew3DS)) && isNew3DS;
    }
    inline bool dontShowAgain = false;
    inline bool preferencesLoaded = false;
    inline bool initialized = false;

    inline bool FirmwareDumpExists()
    {
        struct stat info = {};
        return stat("sdmc:/3ds/dspfirm.cdc", &info) == 0 &&
            S_ISREG(info.st_mode) && info.st_size > 0;
    }

    inline void SavePreferences();

    inline void LoadPreferences()
    {
        FILE* file = std::fopen(PREFERENCES_PATH, "rb");
        if (file)
        {
            Preferences prefs = {};
            const bool valid = std::fread(&prefs, sizeof(prefs), 1, file) == 1;
            std::fclose(file);
            if (valid && prefs.magic == PREFERENCES_MAGIC && prefs.mode <= 2)
            {
                preferredMode = static_cast<Mode>(prefs.mode);
                dontShowAgain = prefs.dontShowAgain != 0;
                preferencesLoaded = true;
            }
        }

        // Migrate an old OpenDSP preference safely on Original 3DS/2DS.
        if (!OpenDSPSupported() && preferredMode == Mode::OpenDSP)
        {
            preferredMode = FirmwareDumpExists() ? Mode::FirmwareDump : Mode::Disabled;
            dontShowAgain = false;
            preferencesLoaded = true;
            SavePreferences();
        }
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
        if (mode == Mode::OpenDSP && !OpenDSPSupported())
            mode = FirmwareDumpExists() ? Mode::FirmwareDump : Mode::Disabled;
        selectedMode = mode;
        preferredMode = mode;
        preferencesLoaded = true;
        if (save) SavePreferences();
    }

    inline void SetPreferredMode(Mode mode)
    {
        if (mode == Mode::OpenDSP && !OpenDSPSupported())
            mode = FirmwareDumpExists() ? Mode::FirmwareDump : Mode::Disabled;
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
        if (selectedMode == Mode::OpenDSP && !OpenDSPSupported())
            return false;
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
