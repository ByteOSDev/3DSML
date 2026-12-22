#include <3ds.h>
#include <citro2d.h>

#include "ui.hpp"
#include "settings.hpp"
#include "launcher.hpp"
#include "modules.hpp"

int main(int, char**)
{
    gfxInitDefault();
    Settings::Load();

    if (!UI::Initialize())
    {
        gfxExit();
        return 1;
    }

    Launcher::App selected = static_cast<Launcher::App>(Settings::Current().lastApp);
    bool inModule = false;
    int animationFrame = 0;
    int launcherExitHold = 0;
    char yacmPath[192] = "sdmc:/";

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

            selected = Modules::Update(selected, pressed, touchPressed, touch,
                yacmPath, sizeof(yacmPath));
            if (selected == Launcher::App::Count || touchedBack)
                inModule = false;
        }
        else
        {
            selected = Launcher::Update(pressed, held, touchPressed, touch);

            if ((pressed & KEY_A) || (touchPressed && Launcher::TouchHitApp(touch)))
            {
                inModule = true;
                Settings::SetLastApp(static_cast<u8>(selected));
                Settings::Save();
            }

            if (held & KEY_B)
                ++launcherExitHold;
            else
                launcherExitHold = 0;

            if (launcherExitHold >= 40)
                break;
        }

        UI::BeginFrame();

        const UI::Palette& colors = UI::Colors();
        C2D_TargetClear(UI::TopTarget(), colors.background);
        C2D_SceneBegin(UI::TopTarget());
        UI::DrawStatusBar();

        if (inModule)
        {
            UI::DrawText(Launcher::Name(selected), 18, 48, 0.82f, colors.ink);
            UI::DrawText(Launcher::Description(selected), 18, 83, 0.48f, colors.muted);
            UI::FillRect(18, 116, 364, 1, colors.line);
            UI::DrawText("3DS Multipurpose Loader", 18, 142, 0.62f, colors.ink);
            UI::DrawText("v0.2.0 development build", 18, 169, 0.45f, colors.muted);
            UI::DrawText("B  Back", 18, 211, 0.45f, colors.accentDark);
        }
        else
        {
            UI::DrawText("3DS Multipurpose Loader", 18, 48, 0.82f, colors.ink);
            UI::DrawText("Selected app", 18, 91, 0.42f, colors.muted);
            UI::DrawText(Launcher::Name(selected), 18, 112, 0.95f, colors.ink);
            UI::DrawText(Launcher::Description(selected), 18, 151, 0.52f, colors.muted);
            UI::FillRect(18, 184, 364, 1, colors.line);
            UI::DrawText("A  Open", 18, 201, 0.43f, colors.accentDark);
            UI::DrawText("Hold B  Exit", 285, 201, 0.43f, colors.muted);
        }

        C2D_TargetClear(UI::BottomTarget(), colors.background);
        C2D_SceneBegin(UI::BottomTarget());

        if (inModule)
            Modules::Draw(selected, yacmPath);
        else
            Launcher::Draw(selected, animationFrame);

        UI::EndFrame();
        ++animationFrame;
    }

    UI::Shutdown();
    gfxExit();
    return 0;
}
