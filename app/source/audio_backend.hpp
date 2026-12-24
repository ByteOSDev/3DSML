#pragma once

#include <3ds.h>
#include <opendsp.h>
#include <sys/stat.h>

namespace AudioBackend
{
    enum class Mode : u8
    {
        Disabled = 0,
        OpenDSP,
        FirmwareDump
    };

    // One shared mode is selected by the boot-time audio setup screen.
    inline Mode selectedMode = Mode::Disabled;
    inline bool initialized = false;

    inline bool FirmwareDumpExists()
    {
        struct stat info = {};
        return stat("sdmc:/3ds/dspfirm.cdc", &info) == 0 &&
            S_ISREG(info.st_mode) && info.st_size > 0;
    }

    inline void SetMode(Mode mode)
    {
        selectedMode = mode;
    }

    inline Mode GetMode()
    {
        return selectedMode;
    }

    inline bool Initialize()
    {
        if (initialized)
            return true;
        if (selectedMode == Mode::Disabled)
            return false;

        const Result result = selectedMode == Mode::OpenDSP ?
            opendspInit() : ndspInit();
        initialized = R_SUCCEEDED(result);
        return initialized;
    }

    inline void Shutdown()
    {
        if (!initialized)
            return;
        if (selectedMode == Mode::OpenDSP)
            opendspExit();
        else if (selectedMode == Mode::FirmwareDump)
            ndspExit();
        initialized = false;
    }
}
