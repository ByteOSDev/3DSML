#include <3ds.h>
#include <citro2d.h>

#include "ui.hpp"
#include "settings.hpp"
#include "launcher.hpp"
#include "modules.hpp"
#include "audio_backend.hpp"

#include <sys/stat.h>
#include <cstring>
#include <cstdio>

namespace
{
    bool SelectAudioBackend()
    {
        AudioBackend::LoadPreferences();
        AudioBackend::Mode chosen = AudioBackend::PreferredMode();
        const bool openDspSupported = AudioBackend::OpenDSPSupported();
        bool showPrompt = AudioBackend::ShouldShowBootPrompt();

        // Never call OpenDSP on an Original 3DS: its mailbox address currently
        // resolves to an unmapped DSP-RAM page and causes an ARM11 data abort.
        if (!openDspSupported && chosen == AudioBackend::Mode::OpenDSP)
        {
            chosen = AudioBackend::FirmwareDumpExists() ?
                AudioBackend::Mode::FirmwareDump : AudioBackend::Mode::Disabled;
            AudioBackend::SetMode(chosen);
            showPrompt = chosen == AudioBackend::Mode::Disabled;
        }

        if (!showPrompt)
        {
            AudioBackend::SetMode(chosen, false);
            if (chosen == AudioBackend::Mode::Disabled)
                return true;
            if (chosen == AudioBackend::Mode::FirmwareDump && !AudioBackend::FirmwareDumpExists())
                showPrompt = true;
            else if (!AudioBackend::Initialize())
                showPrompt = true;
            else
                return true;
        }

        int selection = AudioBackend::PreferredMode() == AudioBackend::Mode::OpenDSP ? 0 :
            AudioBackend::PreferredMode() == AudioBackend::Mode::FirmwareDump ? 1 : 2;
        if (!openDspSupported && selection == 0)
            selection = AudioBackend::FirmwareDumpExists() ? 1 : 2;
        bool dontShow = selection != 2; // Default on for a real audio choice; off for Ignore.
        bool dontShowManuallyChanged = false;
        bool showDumpHelp = false;
        bool complete = false;
        bool accepted = false;

        while (aptMainLoop() && !complete)
        {
            const bool dumpExists = AudioBackend::FirmwareDumpExists();
            hidScanInput();
            const u32 pressed = hidKeysDown();

            if (showDumpHelp)
            {
                if (pressed & KEY_B) showDumpHelp = false;
                if (pressed & KEY_A)
                {
                    showDumpHelp = false;
                    if (AudioBackend::FirmwareDumpExists())
                    {
                        selection = 2;
                    }
                }
            }
            else
            {
                if (pressed & KEY_UP)
                    selection = !openDspSupported ? (selection == 1 ? 2 : 1) : (selection + 2) % 3;
                if (pressed & KEY_DOWN)
                    selection = !openDspSupported ? (selection == 1 ? 2 : 1) : (selection + 1) % 3;
                if ((pressed & (KEY_UP | KEY_DOWN)) && !dontShowManuallyChanged)
                    dontShow = selection != 2;
                if (pressed & KEY_X)
                {
                    dontShow = !dontShow;
                    dontShowManuallyChanged = true;
                }
                if (pressed & KEY_A)
                {
                    if (selection == 1 && !dumpExists)
                        showDumpHelp = true;
                    else
                    {
                        chosen = selection == 0 ? AudioBackend::Mode::OpenDSP :
                            selection == 1 ? AudioBackend::Mode::FirmwareDump :
                                AudioBackend::Mode::Disabled;
                        accepted = true;
                        complete = true;
                    }
                }
                if (pressed & KEY_B)
                {
                    chosen = AudioBackend::Mode::Disabled;
                    accepted = true;
                    complete = true;
                }
            }

            const UI::Palette& colors = UI::Colors();
            const float bootStereoDepth = osGet3DSliderState() * 1.5f;
            gfxSet3D(bootStereoDepth > 0.0f);
            UI::PrepareThemeBackground();
            UI::BeginFrame();
            C2D_TargetClear(UI::TopTarget(), colors.background);
            C2D_TargetClear(UI::TopRightTarget(), colors.background);
            C2D_SceneBegin(UI::TopTarget());
            UI::SetStereoOffset(-bootStereoDepth);
            UI::DrawThemeBackground(true);
            UI::DrawStatusBar();
            UI::DrawCenteredText("3DSML audio setup", 200, 62, 0.78f, colors.ink);
            UI::DrawCenteredText(openDspSupported ?
                "OpenDSP recommended for simple setup + MP3/Ogg" :
                "Original 3DS: use DSP dump or disable audio", 200, 101, 0.36f, colors.muted);

            C2D_SceneBegin(UI::TopRightTarget());
            UI::SetStereoOffset(bootStereoDepth);
            UI::DrawThemeBackground(true);
            UI::DrawStatusBar();
            UI::DrawCenteredText("3DSML audio setup", 200, 62, 0.78f, colors.ink);
            UI::DrawCenteredText("Choose an audio method", 200, 101, 0.42f, colors.muted);

            C2D_TargetClear(UI::BottomTarget(), colors.background);
            C2D_SceneBegin(UI::BottomTarget());
            UI::SetStereoOffset(0.0f);
            if (showDumpHelp)
            {
                UI::DrawText("DSP firmware dump", 14, 12, 0.52f, colors.ink);
                UI::DrawText(openDspSupported ?
                    "OpenDSP is recommended: no dump is needed." :
                    "OpenDSP is not supported on this Original 3DS yet.", 14, 39, 0.40f, colors.muted);
                UI::DrawText("On your 3DS, open the Rosalina menu:", 14, 68, 0.36f, colors.ink);
                UI::DrawText("L + Down + SELECT (default shortcut)", 14, 91, 0.34f, colors.accentDark);
                UI::DrawText("Choose Miscellaneous options, then", 14, 117, 0.34f, colors.ink);
                UI::DrawText("Dump DSP firmware. It creates:", 14, 139, 0.34f, colors.ink);
                UI::DrawText("sdmc:/3ds/dspfirm.cdc", 14, 163, 0.36f, colors.accentDark);
                UI::DrawText("Then relaunch 3DSML. A re-check  B Back", 14, 215, 0.36f, colors.muted);
            }
            else
            {
                const char* labels[3] = {
                    openDspSupported ? "OpenDSP  [RECOMMENDED]" : "OpenDSP  [UNAVAILABLE ON O3DS]",
                    "DSP firmware dump  [ALTERNATIVE]",
                    "Ignore / no sound  [NOT RECOMMENDED]"
                };
                const char* descriptions[3] = {
                    openDspSupported ? "No dump needed; enables built-in MP3/Ogg." :
                        "Disabled: OpenDSP currently crashes on Original 3DS.",
                    dumpExists ? "Uses your existing dspfirm.cdc file." :
                        "Uses a DSP dump created with Rosalina.",
                    "Turns off all 3DSML sound for this session."
                };
                for (int i = 0; i < 3; ++i)
                {
                    const float y = 5.0f + i * 59.0f;
                    if (selection == i) UI::DrawSelection(8, y - 1, 304, 53);
                    const u32 ink = selection == i ? colors.panel : colors.ink;
                    const u32 muted = selection == i ? colors.panel : colors.muted;
                    UI::DrawText(labels[i], 15, y + 4, 0.37f, ink);
                    UI::DrawText(descriptions[i], 15, y + 25, 0.34f, muted);
                }
                UI::DrawText(dumpExists ? "DSP dump detected." : "No DSP dump detected.", 14, 184, 0.32f, colors.accentDark);
                UI::DrawText(dontShow ? "[X] Don't show again: ON" :
                    "[ ] Don't show again: OFF", 14, 202, 0.32f, colors.ink);
                UI::DrawText("UP/DOWN Select  A Confirm  X Toggle", 14, 221, 0.36f, colors.muted);
            }
            UI::SetStereoOffset(0.0f);
            UI::EndFrame();
            gspWaitForVBlank();
        }

        if (!accepted)
            return false;

        AudioBackend::SetDontShowAgain(dontShow);
        AudioBackend::SetMode(chosen);
        if (chosen != AudioBackend::Mode::Disabled && !AudioBackend::Initialize())
        {
            AudioBackend::SetMode(AudioBackend::Mode::Disabled);
            UI::ShowPopup("Audio initialization failed",
                "Choose another audio method in Settings.");
            return true;
        }
        return true;
    }
}

int main(int, char**)
{
    gfxInitDefault();
    Settings::Load();

    if (!UI::Initialize())
    {
        gfxExit();
        return 1;
    }

    if (!SelectAudioBackend())
    {
        AudioBackend::Shutdown();
        UI::Shutdown();
        gfxExit();
        return 0;
    }

    const u8 savedApp = Settings::Current().lastApp;
    Launcher::App selected = savedApp < static_cast<u8>(Launcher::App::Count) ?
        static_cast<Launcher::App>(savedApp) : Launcher::App::Settings;
    Launcher::SetSelected(selected);
    bool inModule = false;
    int animationFrame = 0;
    int transitionFrame = 0;
    u64 nextAutoCheckTime = 0;
    bool updatePromptActive = false;
    bool updateRestartPrompt = false;
    char ignoredUpdateTag[32] = {};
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
            if (Settings::CheckForUpdates() && Settings::UpdateAvailable() &&
                std::strcmp(Settings::LatestTag(), ignoredUpdateTag) != 0)
                updatePromptActive = true;
        }

        touchPosition touch = {};
        static touchPosition lastTouch = {};
        const bool touchDown = (held & KEY_TOUCH) != 0;
        const bool touchPressed = (pressed & KEY_TOUCH) != 0;
        const bool touchReleased = (hidKeysUp() & KEY_TOUCH) != 0;
        if (touchDown)
        {
            hidTouchRead(&touch);
            lastTouch = touch;
        }
        else if (touchReleased)
            touch = lastTouch;

        // Popups on the launcher use the same vertical swipe-to-scroll
        // behavior as module popups.
        static bool popupTouchTracking = false;
        static int popupTouchLastY = 0;
        static int popupSwipeAccumY = 0;
        u32 popupNavigationPressed = pressed;
        if (UI::PopupVisible() && touchDown)
        {
            if (!popupTouchTracking)
            {
                popupTouchTracking = true;
                popupTouchLastY = touch.py;
                popupSwipeAccumY = 0;
            }
            else
            {
                popupSwipeAccumY += touch.py - popupTouchLastY;
                popupTouchLastY = touch.py;
                if (popupSwipeAccumY <= -18)
                {
                    popupNavigationPressed |= KEY_CPAD_DOWN;
                    popupSwipeAccumY += 18;
                }
                else if (popupSwipeAccumY >= 18)
                {
                    popupNavigationPressed |= KEY_CPAD_UP;
                    popupSwipeAccumY -= 18;
                }
            }
        }
        else if (!touchDown)
        {
            popupTouchTracking = false;
            popupSwipeAccumY = 0;
        }

        // Let START leave any open module before update prompts or popups
        // consume the same button. The install routine remains atomic/cancellable
        // and is allowed to finish before returning to the launcher.
        if (inModule && (pressed & KEY_START) && !Modules::IsInstallActive())
        {
            inModule = false;
            selected = static_cast<Launcher::App>(Settings::Current().lastApp);
            Launcher::SetSelected(selected);
        }

        if (updatePromptActive && !inModule)
        {
            if (pressed & KEY_B)
                updatePromptActive = false;
            else if (pressed & KEY_X)
            {
                updatePromptActive = false;
                std::snprintf(ignoredUpdateTag, sizeof(ignoredUpdateTag), "%s", Settings::LatestTag());
            }
            else if (pressed & KEY_A)
            {
                updatePromptActive = false;
                UI::DrawLoadingScreen("3DSML updater", "Downloading the latest CIA");
                if (!Settings::DownloadLatestUpdate())
                    UI::ShowPopup("Update download failed", Settings::UpdateMessage());
                else
                {
                    UI::DrawLoadingScreen("3DSML updater", "Installing the downloaded CIA");
                    if (!Modules::InstallDownloadedUpdate())
                        UI::ShowPopup("Update installation failed",
                            "The update CIA was downloaded but could not be installed. Open Updater for details.");
                    else
                        updateRestartPrompt = true;
                }
            }
        }
        else if (updateRestartPrompt)
        {
            if (pressed & KEY_A)
                break; // Exit cleanly to the HOME Menu; the installed title will use the new files on relaunch.
            else if (pressed & KEY_B)
                updateRestartPrompt = false;
        }
        else if (inModule)
        {
            if (UI::PopupVisible())
            {
                if (popupNavigationPressed & (KEY_UP | KEY_CPAD_UP)) UI::ScrollPopup(-4);
                if (popupNavigationPressed & (KEY_DOWN | KEY_CPAD_DOWN)) UI::ScrollPopup(4);
                const bool musicPopupHandled = Modules::HandleMusicAudioPopupInput(pressed);
                if (!musicPopupHandled && (pressed & (KEY_A | KEY_B)))
                    UI::DismissPopup();
            }
            else
            {
                // Deliver module tap actions on release, not touch-down. The
                // module input layer can then suppress taps after a drag.
                selected = Modules::Update(selected, pressed, touchReleased, touchDown,
                    touch, yacmPath, sizeof(yacmPath));
                if (selected == Launcher::App::Count)
                {
                    inModule = false;
                    selected = static_cast<Launcher::App>(Settings::Current().lastApp);
                    Launcher::SetSelected(selected);
                }
            }
        }
        else
        {
            const bool popupWasVisible = UI::PopupVisible();
            if (popupWasVisible)
            {
                if (popupNavigationPressed & (KEY_UP | KEY_CPAD_UP)) UI::ScrollPopup(-4);
                if (popupNavigationPressed & (KEY_DOWN | KEY_CPAD_DOWN)) UI::ScrollPopup(4);
                const bool musicPopupHandled = Modules::HandleMusicAudioPopupInput(pressed);
                if (!musicPopupHandled && (pressed & (KEY_A | KEY_B)))
                    UI::DismissPopup();
            }
            else
                selected = Launcher::Update(pressed, held, touchPressed, touchDown, touch);

            if (!popupWasVisible &&
                ((pressed & KEY_A) || (touchReleased && Launcher::TouchHitApp(touch))))
            {
                if (selected == Launcher::App::Power)
                    UI::DrawLoadingScreen("Power options", "Opening the power menu");
                else if (selected == Launcher::App::Store)
                    UI::DrawLoadingScreen("Store", "Opening the homebrew catalog");
                else if (selected == Launcher::App::Updater)
                    UI::DrawLoadingScreen("Updater", "Opening update checker");
                else
                    UI::DrawLoadingScreen(Launcher::Name(selected), "Opening application");
                inModule = true;
                Settings::SetLastApp(static_cast<u8>(selected));
                Settings::Save();
            }

            if (!popupWasVisible && (pressed & (KEY_START | KEY_X)))
                break;
        }

        Settings::SetActiveModule(inModule ? static_cast<u8>(selected) : 0);
        Modules::UpdateThemeMusic(inModule, static_cast<u8>(selected));
        Modules::UpdateAudio();
        UI::PrepareThemeBackground();
        UI::BeginFrame();

        const UI::Palette& colors = UI::Colors();
        const float slider = osGet3DSliderState();
        const float stereoDepth = slider * 1.5f;
        gfxSet3D(slider > 0.0f);
        C2D_TargetClear(UI::TopTarget(), colors.background);
        C2D_TargetClear(UI::TopRightTarget(), colors.background);

        C3D_DepthMap(false, -1.0f, 0.0f);
        C3D_DepthTest(false, GPU_ALWAYS, GPU_WRITE_COLOR);
        C2D_SceneBegin(UI::TopTarget());
        UI::SetStereoOffset(-stereoDepth);
        UI::DrawThemeBackground(true);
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

        C3D_DepthTest(false, GPU_ALWAYS, GPU_WRITE_COLOR);
        C2D_SceneBegin(UI::TopRightTarget());
        UI::SetStereoOffset(stereoDepth);
        UI::DrawThemeBackground(true);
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
        UI::SetStereoOffset(0.0f);
        UI::DrawThemeBackground(false);

        if (inModule)
            Modules::Draw(selected, yacmPath);
        else
            Launcher::Draw(selected, animationFrame);

        if (!inModule)
            UI::DrawPopup();
        if (updatePromptActive || updateRestartPrompt)
        {
            const UI::Palette& popupColors = UI::Colors();
            UI::FillRect(8, 58, 304, updateRestartPrompt ? 96.0f : 126.0f,
                popupColors.line);
            UI::FillRect(10, 60, 300, updateRestartPrompt ? 92.0f : 122.0f,
                popupColors.panel);
            if (updateRestartPrompt)
            {
                UI::DrawText("Update installed", 22, 72, 0.60f, popupColors.ink);
                UI::DrawText("Close and reopen 3DSML to apply it.", 22, 101,
                    0.37f, popupColors.muted);
                UI::DrawText("A Restart now   B Later", 22, 129,
                    0.40f, popupColors.accentDark);
            }
            else
            {
                UI::DrawText("3DSML update available", 22, 69, 0.58f,
                    popupColors.ink);
                UI::DrawText(Settings::UpdateMessage(), 22, 95, 0.34f,
                    popupColors.muted);
                UI::DrawText("A Update now", 22, 119, 0.40f,
                    popupColors.accentDark);
                UI::DrawText("B Remind me later", 22, 139, 0.40f,
                    popupColors.ink);
                UI::DrawText("X Ignore this update", 22, 159, 0.40f,
                    popupColors.ink);
            }
        }

        if (Settings::Current().animations &&
            (inModule != wasInModule || (inModule && selected != wasSelected)))
            transitionFrame = 6;
        if (transitionFrame > 0)
        {
            const u8 alpha = static_cast<u8>(transitionFrame * 42);
            C2D_SceneBegin(UI::TopTarget());
            UI::SetStereoOffset(-stereoDepth);
            UI::DrawTransition(alpha, 400.0f);
            C2D_SceneBegin(UI::TopRightTarget());
            UI::SetStereoOffset(stereoDepth);
            UI::DrawTransition(alpha, 400.0f);
            C2D_SceneBegin(UI::BottomTarget());
            UI::SetStereoOffset(0.0f);
            UI::DrawTransition(alpha, 320.0f);
            --transitionFrame;
        }
        else
            transitionFrame = 0;

        UI::SetStereoOffset(0.0f);
        UI::EndFrame();
        ++animationFrame;
    }

    // Stop module-owned streams before shutting down the selected DSP backend.
    // Leaving OpenDSP/NDSP initialized while gfx exits can crash during app quit.
    Modules::Shutdown();
    AudioBackend::Shutdown();
    UI::Shutdown();
    gfxExit();
    return 0;
}
