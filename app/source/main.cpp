#include <3ds.h>
#include <citro2d.h>

#include "ui.hpp"
#include "settings.hpp"
#include "launcher.hpp"
#include "modules.hpp"
#include "model_viewer.hpp"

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
    Launcher::SetSelected(selected);
    bool inModule = false;
    int animationFrame = 0;
    int transitionFrame = 0;
    u64 nextAutoCheckTime = 0;
    char yacmPath[192] = "sdmc:/";

    while (aptMainLoop())
    {
        const bool wasInModule = inModule;
        const Launcher::App wasSelected = selected;
        hidScanInput();
        const u32 pressed = hidKeysDown();
        const u32 held = hidKeysHeld();

        // Run the first check as soon as the app starts, then repeat every
        // five minutes. A failed/offline attempt is retried on the same cadence.
        // The existing Settings toggle still controls whether automatic checks run.
        const u64 now = osGetTime();
        if (Settings::Current().autoCheckUpdates && osGetWifiStrength() > 0 &&
            now >= nextAutoCheckTime)
        {
            nextAutoCheckTime = now + 5ULL * 60ULL * 1000ULL;
            if (Settings::CheckForUpdates() && Settings::UpdateAvailable())
                UI::ShowPopup("3DSML update available", Settings::UpdateMessage());
        }

        touchPosition touch = {};
        const bool touchDown = (held & KEY_TOUCH) != 0;
        const bool touchPressed = (pressed & KEY_TOUCH) != 0;
        if (touchDown)
            hidTouchRead(&touch);

        if (inModule)
        {
            const bool touchedBack = touchPressed &&
                touch.py >= 220 && touch.py <= 240 && touch.px <= 160;

            selected = Modules::Update(selected, pressed, touchPressed, touchDown,
                touch, yacmPath, sizeof(yacmPath));
            if (selected == Launcher::App::Count || touchedBack)
            {
                inModule = false;
                selected = static_cast<Launcher::App>(Settings::Current().lastApp);
                Launcher::SetSelected(selected);
            }
        }
        else
        {
            const bool popupWasVisible = UI::PopupVisible();
            if (popupWasVisible)
            {
                if (pressed & (KEY_A | KEY_B))
                    UI::DismissPopup();
            }
            else
                selected = Launcher::Update(pressed, held, touchPressed, touch);

            if (!popupWasVisible &&
                ((pressed & KEY_A) || (touchPressed && Launcher::TouchHitApp(touch))))
            {
                if (selected == Launcher::App::Power)
                    UI::DrawLoadingScreen("Power options", "Opening the power menu");
                else if (selected == Launcher::App::Store)
                    UI::DrawLoadingScreen("Store", "Opening the homebrew catalog");
                else if (selected == Launcher::App::Updater)
                    UI::DrawLoadingScreen("Updater", "Opening update checker");
                inModule = true;
                Settings::SetLastApp(static_cast<u8>(selected));
                Settings::Save();
            }

            if (!popupWasVisible && (pressed & (KEY_START | KEY_X)))
                break;
        }

        Settings::SetActiveModule(inModule ? static_cast<u8>(selected) : 0);
        UI::BeginFrame();

        const UI::Palette& colors = UI::Colors();
        const bool viewing3D = inModule && selected == Launcher::App::ModelViewer;
        const float slider = osGet3DSliderState();
        gfxSet3D(slider > 0.0f);
        if (viewing3D)
        {
            C3D_RenderTargetClear(UI::TopTarget(), C3D_CLEAR_ALL, colors.background, 0);
            C3D_RenderTargetClear(UI::TopRightTarget(), C3D_CLEAR_ALL, colors.background, 0);
            ModelViewer::Render(UI::TopTarget(), -0.025f * slider);
            ModelViewer::Render(UI::TopRightTarget(), 0.025f * slider);
        }
        else
        {
            C2D_TargetClear(UI::TopTarget(), colors.background);
            C2D_TargetClear(UI::TopRightTarget(), colors.background);
        }

        C3D_DepthTest(false,GPU_ALWAYS,GPU_WRITE_COLOR);
        C2D_SceneBegin(UI::TopTarget());
        UI::DrawStatusBar();
        if (inModule)
            Modules::DrawTop(selected, yacmPath);
        else
        {
            UI::DrawText("3DS Multipurpose Loader", 18, 48, 0.82f, colors.ink);
            UI::DrawText("Selected app", 18, 91, 0.42f, colors.muted);
            UI::DrawText(Launcher::Name(selected), 18, 112, 0.95f, colors.ink);
            UI::DrawText(Launcher::Description(selected), 18, 151, 0.52f, colors.muted);
            UI::FillRect(18, 184, 364, 1, colors.line);
            UI::DrawText("A  Open", 18, 201, 0.43f, colors.accentDark);
            UI::DrawText("START / X  Quit", 276, 201, 0.40f, colors.muted);
        }

        C3D_DepthTest(false,GPU_ALWAYS,GPU_WRITE_COLOR);
        C2D_SceneBegin(UI::TopRightTarget());
        UI::DrawStatusBar();
        if (inModule)
            Modules::DrawTop(selected, yacmPath);
        else
        {
            UI::DrawText("3DS Multipurpose Loader", 18, 48, 0.82f, colors.ink);
            UI::DrawText("Selected app", 18, 91, 0.42f, colors.muted);
            UI::DrawText(Launcher::Name(selected), 18, 112, 0.95f, colors.ink);
            UI::DrawText(Launcher::Description(selected), 18, 151, 0.52f, colors.muted);
            UI::FillRect(18, 184, 364, 1, colors.line);
            UI::DrawText("A  Open", 18, 201, 0.43f, colors.accentDark);
            UI::DrawText("START / X  Quit", 276, 201, 0.40f, colors.muted);
        }

        C2D_TargetClear(UI::BottomTarget(), colors.background);
        C2D_SceneBegin(UI::BottomTarget());

        if (inModule)
            Modules::Draw(selected, yacmPath);
        else
            Launcher::Draw(selected, animationFrame);

        if (!inModule)
            UI::DrawPopup();

        if (Settings::Current().animations &&
            (inModule != wasInModule || (inModule && selected != wasSelected)))
            transitionFrame = 6;
        if (transitionFrame > 0)
        {
            const u8 alpha = static_cast<u8>(transitionFrame * 42);
            C2D_SceneBegin(UI::TopTarget());
            UI::DrawTransition(alpha, 400.0f);
            C2D_SceneBegin(UI::TopRightTarget());
            UI::DrawTransition(alpha, 400.0f);
            C2D_SceneBegin(UI::BottomTarget());
            UI::DrawTransition(alpha, 320.0f);
            --transitionFrame;
        }
        else
            transitionFrame = 0;

        UI::EndFrame();
        ++animationFrame;
    }

    Modules::Shutdown();
    UI::Shutdown();
    gfxExit();
    return 0;
}
