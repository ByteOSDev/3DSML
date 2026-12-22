#include "launcher.hpp"
#include "ui.hpp"

namespace
{
    constexpr int APP_COUNT = 5;
    constexpr float TILE_X = 20.0f;
    constexpr float TILE_Y = 96.0f;
    constexpr float TILE_W = 84.0f;
    constexpr float TILE_H = 88.0f;
    constexpr float TILE_GAP = 8.0f;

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
        0xFF8B7ACB, 0xFF4D9A91, 0xFF6E91C8, 0xFFD18A58, 0xFF68717F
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

        if (touchDown && touch.py >= 76 && touch.py <= 210)
        {
            const int touched = (touch.px - static_cast<int>(TILE_X)) /
                static_cast<int>(TILE_W + TILE_GAP);

            if (touched >= 0 && touched < APP_COUNT)
            {
                const float left = TILE_X + touched * (TILE_W + TILE_GAP);
                if (touch.px >= left && touch.px <= left + TILE_W)
                    selectedIndex = touched;
            }
        }

        return static_cast<App>(selectedIndex);
    }

    void Draw(App selected, int)
    {
        const int selectedId = static_cast<int>(selected);

        UI::FillRect(0, 0, 320, 240, UI::COLOR_BACKGROUND);
        UI::DrawText("YOUR 3DS, MORE USEFUL", 16, 24, 0.48f, UI::COLOR_MUTED);
        UI::DrawText("Choose an app", 16, 43, 0.78f, UI::COLOR_INK);

        for (int i = 0; i < APP_COUNT; ++i)
        {
            const float x = TILE_X + i * (TILE_W + TILE_GAP);
            const bool active = i == selectedId;

            UI::FillRect(x - (active ? 2 : 0), TILE_Y - (active ? 5 : 0),
                TILE_W + (active ? 4 : 0), TILE_H + (active ? 10 : 0),
                active ? UI::COLOR_ACCENT : UI::COLOR_PANEL);

            UI::FillRect(x + 10, TILE_Y + 10, TILE_W - 20, 42, colors[i]);
            UI::DrawCenteredText(names[i], x + TILE_W / 2, TILE_Y + 61,
                0.43f, active ? 0xFFFFFFFF : UI::COLOR_INK);
        }

        UI::FillRect(16, 202, 288, 1, UI::COLOR_LINE);
        UI::DrawText("LEFT / RIGHT  Select", 16, 214, 0.40f, UI::COLOR_MUTED);
        UI::DrawText("A  Open", 190, 214, 0.40f, UI::COLOR_MUTED);
    }
}
