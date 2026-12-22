#pragma once

#include <3ds.h>
#include "launcher.hpp"

namespace Modules
{
    void Draw(Launcher::App app, const char* path);
    Launcher::App Update(Launcher::App app, u32 pressed, bool touchPressed,
        const touchPosition& touch, char* path, unsigned pathSize);
}
