#pragma once

#include <3ds.h>
#include "launcher.hpp"

namespace Modules
{
    void UpdateThemeMusic(bool inModule, u8 activeModule);
    bool HandleMusicAudioPopupInput(u32 pressed);
    void UpdateAudio();
    void Shutdown();
    bool IsInstallActive();
    bool InstallDownloadedUpdate();
    void DrawTop(Launcher::App app, const char* path);
    void Draw(Launcher::App app, const char* path);
    Launcher::App Update(Launcher::App app, u32 pressed, bool touchPressed,
        bool touchDown, const touchPosition& touch, char* path, unsigned pathSize);
}
