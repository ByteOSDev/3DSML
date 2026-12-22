#pragma once

#include <3ds.h>
#include "launcher.hpp"

namespace Modules
{
    void Draw(Launcher::App app);
    Launcher::App Update(Launcher::App app, u32 pressed);
}
