#include <3ds.h>
#include <citro2d.h>

#include "ui.hpp"
#include "launcher.hpp"
#include "modules.hpp"

int main(int, char**)
{
    gfxInitDefault();

    if (!UI::Initialize())
    {
        gfxExit();
        return 1;
    }

    Launcher::App selected = Launcher::App::Settings;
    bool inModule = false;
    int animationFrame = 0;
    int launcherExitHold = 0;

    while (aptMainLoop())
    {
        hidScanInput();
        const u32 pressed = hidKeysDown();
        const u32 held = hidKeysHeld();

        touchPosition touch = {};
        const bool touchDown = (held & KEY_TOUCH) != 0;
        const bool touchPressed = (pressed & KEY_TOUCH) != 0;
        if (touchDown)
            hidTouchRead(&touch);

        if (inModule)
        {
            const bool touchedBack = touchPressed &&
                touch.py >= 198 && touch.py <= 240 && touch.px <= 160;

            if ((pressed & KEY_B) || touchedBack)
                inModule = false;
        }
        else
        {
            selected = Launcher::Update(pressed, held, touchPressed, touch);

            if ((pressed & KEY_A) || (touchPressed && Launcher::TouchHitApp(touch)))
                inModule = true;

            if (held & KEY_B)
                ++launcherExitHold;
            else
                launcherExitHold = 0;

            if (launcherExitHold >= 40)
                break;
        }

        UI::BeginFrame();

        C2D_TargetClear(UI::TopTarget(), UI::COLOR_BACKGROUND);
        C2D_SceneBegin(UI::TopTarget());
        UI::DrawStatusBar();

        if (inModule)
        {
            UI::DrawText(Launcher::Name(selected), 18, 48, 0.82f, UI::COLOR_INK);
            UI::DrawText(Launcher::Description(selected), 18, 83, 0.48f, UI::COLOR_MUTED);
            UI::FillRect(18, 116, 364, 1, UI::COLOR_LINE);
            UI::DrawText("3DS Multipurpose Loader", 18, 142, 0.62f, UI::COLOR_INK);
            UI::DrawText("Module foundation build", 18, 169, 0.45f, UI::COLOR_MUTED);
            UI::DrawText("B  Back", 18, 211, 0.45f, UI::COLOR_ACCENT_DK);
        }
        else
        {
            UI::DrawText("3DS Multipurpose Loader", 18, 48, 0.82f, UI::COLOR_INK);
            UI::DrawText("Selected app", 18, 91, 0.42f, UI::COLOR_MUTED);
            UI::DrawText(Launcher::Name(selected), 18, 112, 0.95f, UI::COLOR_INK);
            UI::DrawText(Launcher::Description(selected), 18, 151, 0.52f, UI::COLOR_MUTED);
            UI::FillRect(18, 184, 364, 1, UI::COLOR_LINE);
            UI::DrawText("A  Open", 18, 201, 0.43f, UI::COLOR_ACCENT_DK);
            UI::DrawText("Hold B  Exit", 285, 201, 0.43f, UI::COLOR_MUTED);
        }

        C2D_TargetClear(UI::BottomTarget(), UI::COLOR_BACKGROUND);
        C2D_SceneBegin(UI::BottomTarget());

        if (inModule)
            Modules::Draw(selected);
        else
            Launcher::Draw(selected, animationFrame);

        UI::EndFrame();
        ++animationFrame;
    }

    UI::Shutdown();
    gfxExit();
    return 0;
}
