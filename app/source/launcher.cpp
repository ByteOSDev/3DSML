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
}

namespace Launcher
{
    const char* Name(App app)
    {
        return names[static_cast<int>(app)];
    }

    const char* Description(App app)
    {
        return descriptions[static_cast<int>(app)];
    }

    App Update(u32 pressed, u32, bool touchDown, const touchPosition& touch)
    {
        if (pressed & KEY_LEFT)
            selectedIndex = (selectedIndex + APP_COUNT - 1) % APP_COUNT;
        if (pressed & KEY_RIGHT)
            selectedIndex = (selectedIndex + 1) % APP_COUNT;

        const int firstVisible = selectedIndex < 2 ? 0 :
            (selectedIndex > 2 ? APP_COUNT - 3 : 1);

        if (touchDown && touch.py >= 76 && touch.py <= 210 &&
            touch.px >= TILE_X && touch.px < TILE_X + 3 * TILE_W + 2 * TILE_GAP)
        {
            const int visibleSlot = (touch.px - static_cast<int>(TILE_X)) /
                static_cast<int>(TILE_W + TILE_GAP);
            const float tileLeft = TILE_X + visibleSlot * (TILE_W + TILE_GAP);

            if (visibleSlot >= 0 && visibleSlot < 3 &&
                touch.px <= tileLeft + TILE_W)
                selectedIndex = firstVisible + visibleSlot;
        }

        return static_cast<App>(selectedIndex);
    }

    void Draw(App selected, int)
    {
        const int selectedId = static_cast<int>(selected);
        const int firstVisible = selectedId < 2 ? 0 :
            (selectedId > 2 ? APP_COUNT - 3 : 1);

        UI::FillRect(0, 0, 320, 240, UI::COLOR_BACKGROUND);
        UI::DrawText("YOUR 3DS, MORE USEFUL", 16, 24, 0.48f, UI::COLOR_MUTED);
        UI::DrawText("Choose an app", 16, 43, 0.78f, UI::COLOR_INK);

        for (int slot = 0; slot < 3; ++slot)
        {
            const int appIndex = firstVisible + slot;
            const float x = TILE_X + slot * (TILE_W + TILE_GAP);
            const bool active = appIndex == selectedId;

            UI::FillRect(x - (active ? 2 : 0), TILE_Y - (active ? 5 : 0),
                TILE_W + (active ? 4 : 0), TILE_H + (active ? 10 : 0),
                active ? UI::COLOR_ACCENT : UI::COLOR_PANEL);

            UI::FillRect(x + 18, TILE_Y + 10, TILE_W - 36, 42, colors[appIndex]);
            UI::DrawCenteredText(names[appIndex], x + TILE_W / 2, TILE_Y + 62,
                0.43f, active ? UI::COLOR_PANEL : UI::COLOR_INK);
        }

        UI::FillRect(16, 202, 288, 1, UI::COLOR_LINE);
        UI::DrawText("LEFT / RIGHT  Select", 16, 214, 0.40f, UI::COLOR_MUTED);
        UI::DrawText("A  Open", 190, 214, 0.40f, UI::COLOR_MUTED);
    }
}
