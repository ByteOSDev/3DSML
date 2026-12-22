#include "modules.hpp"
#include "ui.hpp"

namespace Modules
{
    void Draw(Launcher::App app)
    {
        UI::FillRect(0, 0, 320, 240, UI::COLOR_BACKGROUND);
        UI::DrawText(Launcher::Name(app), 18, 24, 0.85f, UI::COLOR_INK);
        UI::DrawText(Launcher::Description(app), 18, 54, 0.48f, UI::COLOR_MUTED);

        UI::FillRect(18, 91, 284, 1, UI::COLOR_LINE);
        UI::DrawText("This module is being built.", 18, 112, 0.52f, UI::COLOR_INK);
        UI::DrawText("The launcher and navigation foundation", 18, 136, 0.42f, UI::COLOR_MUTED);
        UI::DrawText("are in place. Module features come next.", 18, 153, 0.42f, UI::COLOR_MUTED);
        UI::DrawText("B  Back to launcher", 18, 210, 0.43f, UI::COLOR_ACCENT_DK);
    }

    Launcher::App Update(Launcher::App app, u32 pressed)
    {
        if (pressed & KEY_B)
            return Launcher::App::Count;

        return app;
    }
}
