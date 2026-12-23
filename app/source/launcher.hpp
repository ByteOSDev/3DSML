#pragma once

#include <3ds.h>

namespace Launcher
{
    enum class App
    {
        Settings,
        YACM,
        Music,
        Notes,
        Power,
        Store,
        Help,
        Updater,
        ModelViewer,
        Count
    };

    App Update(u32 pressed, u32 held, bool touchPressed, const touchPosition& touch);
    bool TouchHitApp(const touchPosition& touch);
    void SetSelected(App app);
    void Draw(App selected, int animationFrame);
    const char* Name(App app);
    const char* Description(App app);
}
