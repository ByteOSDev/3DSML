#include "launcher.hpp"
#include "ui.hpp"
#include "settings.hpp"
#include <cmath>

namespace
{
    constexpr int APP_COUNT = 9;
    constexpr float TILE_X = 16.0f;
    constexpr float TILE_Y = 96.0f;
    constexpr float TILE_W = 88.0f;
    constexpr float TILE_H = 88.0f;
    constexpr float TILE_GAP = 12.0f;

    const char* names[APP_COUNT] = {
        "Settings", "YACM", "Music", "Notes", "Power", "Store", "Help", "Updater", "3D Viewer"
    };

    const char* descriptions[APP_COUNT] = {
        "Personalize 3DSML",
        "Manage titles and files",
        "Play music from your SD",
        "Write and draw notes",
        "Console power options", "Homebrew downloads", "Learn 3DS homebrew", "Manage updates", "View OBJ models in 3D"
    };

    const u32 colors[APP_COUNT] = {
        C2D_Color32(139, 122, 203, 255),
        C2D_Color32(77, 154, 145, 255),
        C2D_Color32(110, 145, 200, 255),
        C2D_Color32(209, 138, 88, 255),
        C2D_Color32(104, 113, 127, 255),
        C2D_Color32(205, 135, 74, 255),
        C2D_Color32(74, 143, 184, 255),
        C2D_Color32(92, 151, 112, 255),
        C2D_Color32(117, 125, 164, 255)
    };

    int selectedIndex = 0;
    float pageIndicatorX = TILE_X + TILE_W / 2.0f;
    float menuScroll = 0.0f;
    bool pageIndicatorReady = false;

    int FirstVisible(int selected)
    {
        if (selected < 2)
            return 0;
        if (selected > APP_COUNT - 2)
            return APP_COUNT - 3;
        return selected - 1;
    }
}

namespace Launcher
{
    void SetSelected(App app)
    {
        const int index = static_cast<int>(app);
        if (index >= 0 && index < APP_COUNT)
            selectedIndex = index;
    }

    const char* Name(App app)
    {
        const int index = static_cast<int>(app);
        return index >= 0 && index < APP_COUNT ? names[index] : "Unknown";
    }

    const char* Description(App app)
    {
        const int index = static_cast<int>(app);
        return index >= 0 && index < APP_COUNT ? descriptions[index] : "";
    }

    bool TouchHitApp(const touchPosition& touch)
    {
        if (touch.py < TILE_Y || touch.py > TILE_Y + TILE_H)
            return false;

        for (int slot = 0; slot < 3; ++slot)
        {
            const float left = TILE_X + slot * (TILE_W + TILE_GAP);
        if (touch.px >= left && touch.px <= left + TILE_W)
                return true;
        }
        return false;
    }

    App Update(u32 pressed, u32, bool touchPressed, const touchPosition& touch)
    {
        if ((pressed & (KEY_LEFT | KEY_L)) && selectedIndex > 0)
            --selectedIndex;
        if ((pressed & (KEY_RIGHT | KEY_R)) && selectedIndex < APP_COUNT - 1)
            ++selectedIndex;

        if (touchPressed && TouchHitApp(touch))
        {
            const int visibleSlot = (touch.px - static_cast<int>(TILE_X) +
                static_cast<int>(TILE_W / 2.0f)) /
                static_cast<int>(TILE_W + TILE_GAP);
            selectedIndex = static_cast<int>(menuScroll + visibleSlot + 0.5f);
            if (selectedIndex < 0) selectedIndex = 0;
            if (selectedIndex >= APP_COUNT) selectedIndex = APP_COUNT - 1;
        }

        return static_cast<App>(selectedIndex);
    }

    void Draw(App selected, int animationFrame)
    {
        const int selectedId = static_cast<int>(selected);
        const int firstVisible = FirstVisible(selectedId);
        const UI::Palette& palette = UI::Colors();

        if (!pageIndicatorReady)
        {
            menuScroll = static_cast<float>(firstVisible);
            pageIndicatorReady = true;
        }
        if (Settings::Current().animations)
            menuScroll += (static_cast<float>(firstVisible) - menuScroll) * 0.22f;
        else
            menuScroll = static_cast<float>(firstVisible);

        const float targetX = TILE_X + (selectedId - menuScroll) *
            (TILE_W + TILE_GAP) + TILE_W / 2.0f;
        if (Settings::Current().animations)
            pageIndicatorX += (targetX - pageIndicatorX) * 0.24f;
        else
            pageIndicatorX = targetX;
        UI::FillRect(0, 0, 320, 240, palette.background);
        UI::DrawText("YOUR 3DS, MORE USEFUL", 16, 24, 0.48f, palette.muted);
        UI::DrawText("Choose an app", 16, 43, 0.78f, palette.ink);

        for (int appIndex = 0; appIndex < APP_COUNT; ++appIndex)
        {
            const float x = TILE_X + (appIndex - menuScroll) * (TILE_W + TILE_GAP);
            if (x <= -TILE_W || x >= 320.0f)
                continue;
            const bool active = appIndex == selectedId;

            const float bob = active && Settings::Current().animations ?
                std::sin(static_cast<float>(animationFrame) * 0.075f) * 1.2f : 0.0f;
            UI::FillRect(x, TILE_Y + bob, TILE_W, TILE_H, active ? palette.accent : palette.panel);

            UI::FillRect(x + 18, TILE_Y + 10 + bob, TILE_W - 36, 42, colors[appIndex]);
            const float iconX = x + TILE_W / 2.0f;
            const float iconY = TILE_Y + 31.0f + bob;
            const u32 iconInk = C2D_Color32(255, 255, 255, 235);
            if (appIndex == 0) // settings gear
            {
                UI::FillRect(iconX - 3, iconY - 16, 6, 32, iconInk);
                UI::FillRect(iconX - 16, iconY - 3, 32, 6, iconInk);
                UI::FillRect(iconX - 12, iconY - 12, 8, 8, iconInk);
                UI::FillRect(iconX + 4, iconY - 12, 8, 8, iconInk);
                UI::FillRect(iconX - 12, iconY + 4, 8, 8, iconInk);
                UI::FillRect(iconX + 4, iconY + 4, 8, 8, iconInk);
                UI::FillRect(iconX - 8, iconY - 8, 16, 16, iconInk);
                UI::FillRect(iconX - 4, iconY - 4, 8, 8, colors[appIndex]);
            }
            else if (appIndex == 1) // folder
            {
                UI::FillRect(iconX - 15, iconY - 8, 30, 18, iconInk);
                UI::FillRect(iconX - 12, iconY - 11, 12, 5, iconInk);
                UI::FillRect(iconX - 10, iconY - 5, 20, 2, colors[appIndex]);
            }
            else if (appIndex == 2) // eighth note
            {
                UI::FillRect(iconX + 3, iconY - 14, 4, 22, iconInk);
                UI::DrawLine(iconX + 5, iconY - 14, iconX + 14, iconY - 9, 4.0f, iconInk);
                UI::DrawLine(iconX + 14, iconY - 9, iconX + 14, iconY - 3, 4.0f, iconInk);
                UI::FillRect(iconX - 5, iconY + 5, 12, 6, iconInk);
            }
            else if (appIndex == 3) // notes page
            {
                UI::FillRect(iconX - 12, iconY - 15, 24, 30, iconInk);
                UI::FillRect(iconX - 7, iconY - 8, 14, 2, colors[appIndex]);
                UI::FillRect(iconX - 7, iconY - 2, 14, 2, colors[appIndex]);
                UI::FillRect(iconX - 7, iconY + 4, 10, 2, colors[appIndex]);
            }
            else if (appIndex == 4) // power
            {
                UI::FillRect(iconX - 2, iconY - 14, 4, 17, iconInk);
                UI::DrawLine(iconX - 8, iconY - 7, iconX - 13, iconY - 1, 3.0f, iconInk);
                UI::DrawLine(iconX - 13, iconY - 1, iconX - 14, iconY + 7, 3.0f, iconInk);
                UI::DrawLine(iconX - 14, iconY + 7, iconX - 8, iconY + 13, 3.0f, iconInk);
                UI::DrawLine(iconX - 8, iconY + 13, iconX + 8, iconY + 13, 3.0f, iconInk);
                UI::DrawLine(iconX + 8, iconY + 13, iconX + 14, iconY + 7, 3.0f, iconInk);
                UI::DrawLine(iconX + 14, iconY + 7, iconX + 13, iconY - 1, 3.0f, iconInk);
                UI::DrawLine(iconX + 13, iconY - 1, iconX + 8, iconY - 7, 3.0f, iconInk);
            }
            else if (appIndex == 5) // shopping bag
            {
                UI::FillRect(iconX - 14, iconY - 5, 28, 19, iconInk);
                UI::DrawLine(iconX - 8, iconY - 5, iconX - 6, iconY - 12, 3.0f, iconInk);
                UI::DrawLine(iconX - 6, iconY - 12, iconX + 6, iconY - 12, 3.0f, iconInk);
                UI::DrawLine(iconX + 6, iconY - 12, iconX + 8, iconY - 5, 3.0f, iconInk);
                UI::FillRect(iconX - 2, iconY + 1, 4, 8, colors[appIndex]);
            }
            else if (appIndex == 6) // help question mark
            {
                UI::DrawCenteredText("?", iconX, iconY - 15, 1.55f, iconInk);
            }
            else if (appIndex == 7) // updater icon
            {
                UI::FillRect(iconX - 2, iconY - 14, 4, 20, iconInk);
                UI::DrawLine(iconX - 10, iconY - 2, iconX, iconY + 9, 4.5f, iconInk);
                UI::DrawLine(iconX, iconY + 9, iconX + 10, iconY - 2, 4.5f, iconInk);
                UI::FillRect(iconX - 15, iconY + 11, 30, 4, iconInk);
            }
            else // 3D cube
            {
                UI::DrawLine(iconX,iconY-15,iconX+14,iconY-7,2.5f,iconInk);
                UI::DrawLine(iconX+14,iconY-7,iconX,iconY+2,2.5f,iconInk);
                UI::DrawLine(iconX,iconY+2,iconX-14,iconY-7,2.5f,iconInk);
                UI::DrawLine(iconX-14,iconY-7,iconX,iconY-15,2.5f,iconInk);
                UI::DrawLine(iconX-14,iconY-7,iconX-14,iconY+9,2.5f,iconInk);
                UI::DrawLine(iconX+14,iconY-7,iconX+14,iconY+9,2.5f,iconInk);
                UI::DrawLine(iconX-14,iconY+9,iconX,iconY+17,2.5f,iconInk);
                UI::DrawLine(iconX+14,iconY+9,iconX,iconY+17,2.5f,iconInk);
                UI::DrawLine(iconX,iconY+2,iconX,iconY+17,2.5f,iconInk);
            }
            UI::DrawCenteredText(names[appIndex], x + TILE_W / 2, TILE_Y + 62 + bob,
                0.43f, active ? palette.panel : palette.ink);
        }

        UI::FillRect(pageIndicatorX - 17, 188, 34, 3, palette.accent);
        for (int dot = 0; dot < APP_COUNT; ++dot)
            UI::FillRect(120.0f + dot * 11.0f, 196, dot == selectedId ? 7.0f : 5.0f,
                5.0f, dot == selectedId ? palette.accentDark : palette.line);
        UI::FillRect(16, 205, 288, 1, palette.line);
        UI::DrawText("D-PAD / L/R  Select", 16, 216, 0.40f, palette.muted);
        UI::DrawText("A Open   START/X Quit", 154, 216, 0.38f, palette.muted);
    }
}
