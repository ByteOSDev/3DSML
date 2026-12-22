#include "launcher.hpp"
#include "ui.hpp"

namespace
{
    constexpr int APP_COUNT = 5;
    constexpr float TILE_X = 16.0f;
    constexpr float TILE_Y = 96.0f;
    constexpr float TILE_W = 88.0f;
    constexpr float TILE_H = 88.0f;
    constexpr float TILE_GAP = 12.0f;

    const char* names[APP_COUNT] = {
        "Settings", "YACM", "Music", "Notes", "Power"
    };

    const char* descriptions[APP_COUNT] = {
        "Personalize 3DSML",
        "Manage titles and files",
        "Play music from your SD",
        "Write and draw notes",
        "Console power options"
    };

    const u32 colors[APP_COUNT] = {
        C2D_Color32(139, 122, 203, 255),
        C2D_Color32(77, 154, 145, 255),
        C2D_Color32(110, 145, 200, 255),
        C2D_Color32(209, 138, 88, 255),
        C2D_Color32(104, 113, 127, 255)
    };

    int selectedIndex = 0;

    int FirstVisible(int selected)
    {
        if (selected < 2)
            return 0;
        if (selected > 2)
            return APP_COUNT - 3;
        return 1;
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
        if (pressed & KEY_LEFT)
            selectedIndex = (selectedIndex + APP_COUNT - 1) % APP_COUNT;
        if (pressed & KEY_RIGHT)
            selectedIndex = (selectedIndex + 1) % APP_COUNT;

        if (touchPressed && TouchHitApp(touch))
        {
            const int firstVisible = FirstVisible(selectedIndex);
            const int visibleSlot = (touch.px - static_cast<int>(TILE_X)) /
                static_cast<int>(TILE_W + TILE_GAP);
            selectedIndex = firstVisible + visibleSlot;
        }

        return static_cast<App>(selectedIndex);
    }

    void Draw(App selected, int)
    {
        const int selectedId = static_cast<int>(selected);
        const int firstVisible = FirstVisible(selectedId);

        const UI::Palette& palette = UI::Colors();
        UI::FillRect(0, 0, 320, 240, palette.background);
        UI::DrawText("YOUR 3DS, MORE USEFUL", 16, 24, 0.48f, palette.muted);
        UI::DrawText("Choose an app", 16, 43, 0.78f, palette.ink);

        for (int slot = 0; slot < 3; ++slot)
        {
            const int appIndex = firstVisible + slot;
            const float x = TILE_X + slot * (TILE_W + TILE_GAP);
            const bool active = appIndex == selectedId;

            UI::FillRect(x - (active ? 2 : 0), TILE_Y - (active ? 5 : 0),
                TILE_W + (active ? 4 : 0), TILE_H + (active ? 10 : 0),
                active ? palette.accent : palette.panel);

            UI::FillRect(x + 18, TILE_Y + 10, TILE_W - 36, 42, colors[appIndex]);
            UI::DrawCenteredText(names[appIndex], x + TILE_W / 2, TILE_Y + 62,
                0.43f, active ? palette.panel : palette.ink);
        }

        UI::FillRect(16, 202, 288, 1, palette.line);
        UI::DrawText("LEFT / RIGHT  Select", 16, 214, 0.40f, palette.muted);
        UI::DrawText("A  Open", 190, 214, 0.40f, palette.muted);
    }
}
