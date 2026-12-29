#include "launcher.hpp"
#include "ui.hpp"
#include "settings.hpp"
#include <cmath>

namespace
{
    constexpr int APP_COUNT = static_cast<int>(Launcher::App::Count);
    constexpr float TILE_X = 16.0f;
    constexpr float TILE_Y = 96.0f;
    constexpr float TILE_W = 88.0f;
    constexpr float TILE_H = 88.0f;
    float TileGap() { return static_cast<float>(Settings::Current().iconSpacing); }

    const char* names[APP_COUNT] = {
        "Settings", "YACM", "Music", "Notes", "Power", "Store", "Help", "Updater"
    };

    const char* descriptions[APP_COUNT] = {
        "Personalize 3DSML",
        "Manage titles and files",
        "Play music from your SD",
        "Write and draw notes",
        "Console power options", "Homebrew downloads", "Learn 3DS homebrew", "Manage updates"
    };

    const u32 colors[APP_COUNT] = {
        C2D_Color32(139, 122, 203, 255),
        C2D_Color32(77, 154, 145, 255),
        C2D_Color32(110, 145, 200, 255),
        C2D_Color32(209, 138, 88, 255),
        C2D_Color32(104, 113, 127, 255),
        C2D_Color32(205, 135, 74, 255),
        C2D_Color32(74, 143, 184, 255),
        C2D_Color32(92, 151, 112, 255)
    };

    int selectedIndex = 0;
    float pageIndicatorX = TILE_X + TILE_W / 2.0f;
    float menuScroll = 0.0f;
    bool pageIndicatorReady = false;
    bool launcherTouchTracking = false;
    bool launcherTouchDragged = false;
    int launcherTouchStartX = 0;
    int launcherTouchStartY = 0;
    int launcherTouchLastX = 0;
    int launcherTouchLastY = 0;
    int launcherSwipeAccumX = 0;
    int launcherSwipeAccumY = 0;
    float launcherTouchStartScroll = 0.0f;

    int FirstVisible(int selected)
    {
        if (selected < 2)
            return 0;
        if (selected > APP_COUNT - 2)
            return APP_COUNT - 3;
        return selected - 1;
    }

    void DrawListIcon(int appIndex, float centerX, float centerY, u32 background)
    {
        const u32 ink = C2D_Color32(255, 255, 255, 255);
        if (appIndex == 0)
        {
            UI::FillRect(centerX - 1, centerY - 6, 2, 12, ink);
            UI::FillRect(centerX - 6, centerY - 1, 12, 2, ink);
            UI::FillRect(centerX - 3, centerY - 3, 6, 6, background);
        }
        else if (appIndex == 1)
        {
            UI::FillRect(centerX - 6, centerY - 3, 12, 8, ink);
            UI::FillRect(centerX - 5, centerY - 5, 6, 3, ink);
            UI::FillRect(centerX - 4, centerY - 1, 8, 1, background);
        }
        else if (appIndex == 2)
        {
            UI::FillRect(centerX, centerY - 6, 2, 9, ink);
            UI::DrawLine(centerX + 1, centerY - 6, centerX + 5, centerY - 4, 1.5f, ink);
            UI::FillRect(centerX - 6, centerY + 2, 7, 3, ink);
        }
        else if (appIndex == 3)
        {
            UI::FillRect(centerX - 5, centerY - 6, 10, 12, ink);
            UI::FillRect(centerX - 3, centerY - 3, 6, 1, background);
            UI::FillRect(centerX - 3, centerY, 6, 1, background);
            UI::FillRect(centerX - 3, centerY + 3, 4, 1, background);
        }
        else if (appIndex == 4)
        {
            UI::FillRect(centerX - 1, centerY - 6, 2, 7, ink);
            UI::DrawLine(centerX - 4, centerY - 3, centerX - 6, centerY, 1.5f, ink);
            UI::DrawLine(centerX - 6, centerY, centerX - 5, centerY + 4, 1.5f, ink);
            UI::DrawLine(centerX - 5, centerY + 4, centerX + 5, centerY + 4, 1.5f, ink);
            UI::DrawLine(centerX + 5, centerY + 4, centerX + 6, centerY, 1.5f, ink);
            UI::DrawLine(centerX + 6, centerY, centerX + 4, centerY - 3, 1.5f, ink);
        }
        else if (appIndex == 5)
        {
            UI::FillRect(centerX - 7, centerY - 1, 14, 9, ink);
            UI::DrawLine(centerX - 4, centerY - 1, centerX - 4, centerY - 5, 2.0f, ink);
            UI::DrawLine(centerX - 4, centerY - 5, centerX + 4, centerY - 5, 2.0f, ink);
            UI::DrawLine(centerX + 4, centerY - 5, centerX + 4, centerY - 1, 2.0f, ink);
            UI::FillRect(centerX - 4, centerY + 2, 8, 1, background);
        }
        else if (appIndex == 6)
        {
            UI::DrawLine(centerX - 4, centerY - 4, centerX - 3, centerY - 7, 1.8f, ink);
            UI::DrawLine(centerX - 3, centerY - 7, centerX + 3, centerY - 7, 1.8f, ink);
            UI::DrawLine(centerX + 3, centerY - 7, centerX + 4, centerY - 3, 1.8f, ink);
            UI::DrawLine(centerX + 4, centerY - 3, centerX, centerY + 1, 1.8f, ink);
            UI::FillRect(centerX - 1, centerY + 4, 2, 2, ink);
        }
        else
        {
            UI::FillRect(centerX - 1, centerY - 6, 2, 8, ink);
            UI::DrawLine(centerX - 4, centerY - 1, centerX, centerY + 4, 1.7f, ink);
            UI::DrawLine(centerX, centerY + 4, centerX + 4, centerY - 1, 1.7f, ink);
            UI::FillRect(centerX - 6, centerY + 5, 12, 2, ink);
        }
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
        // This is called by the main loop only on touch release. A gesture that
        // moved the carousel is navigation, never an activation.
        if (launcherTouchDragged)
        {
            launcherTouchDragged = false;
            launcherTouchTracking = false;
            return false;
        }
        launcherTouchTracking = false;
        const Settings::Layout layout = Settings::Current().layout;
        if (layout == Settings::Layout::Regular)
        {
            if (touch.py < TILE_Y || touch.py >= TILE_Y + TILE_H)
                return false;
            const float step = TILE_W + TileGap();
            const float offset = touch.px - TILE_X + menuScroll * step;
            if (offset < 0.0f)
                return false;
            const int candidate = static_cast<int>(offset / step);
            const float withinTile = offset - candidate * step;
            return candidate >= 0 && candidate < APP_COUNT &&
                withinTile >= 0.0f && withinTile < TILE_W;
        }
        if (layout == Settings::Layout::List)
            return touch.py >= 66 && touch.py < 66 + APP_COUNT * 18 &&
                touch.px >= 10 && touch.px <= 310;

        const int rows = Settings::Current().gridRows;
        const int capacity = 4 * rows;
        const int first = (selectedIndex / capacity) * capacity;
        const int column = (static_cast<int>(touch.px) - 10) / 77;
        const int row = (static_cast<int>(touch.py) - 64) / 53;
        if (column < 0 || column >= 4 || row < 0 || row >= rows)
            return false;
        const float tileX = 10.0f + column * 77.0f;
        const float tileY = 64.0f + row * 53.0f;
        const int candidate = first + row * 4 + column;
        return candidate < APP_COUNT && touch.px >= tileX && touch.px < tileX + 72 &&
            touch.py >= tileY && touch.py < tileY + 49;
    }

    App Update(u32 pressed, u32, bool touchPressed, bool touchDown, const touchPosition& touch)
    {
        const Settings::Layout layout = Settings::Current().layout;
        if (touchPressed)
        {
            launcherTouchTracking = true;
            launcherTouchDragged = false;
            launcherTouchStartX = launcherTouchLastX = touch.px;
            launcherTouchStartY = launcherTouchLastY = touch.py;
            launcherTouchStartScroll = menuScroll;
            launcherSwipeAccumX = launcherSwipeAccumY = 0;

            // A press selects an item, but does not activate it. Activation is
            // handled separately on release after confirming this was a tap.
            if (layout == Settings::Layout::Regular &&
                touch.py >= TILE_Y && touch.py < TILE_Y + TILE_H)
            {
                const float step = TILE_W + TileGap();
                const float offset = touch.px - TILE_X + menuScroll * step;
                if (offset >= 0.0f)
                {
                    const int candidate = static_cast<int>(offset / step);
                    const float withinTile = offset - candidate * step;
                    if (candidate >= 0 && candidate < APP_COUNT &&
                        withinTile >= 0.0f && withinTile < TILE_W)
                        selectedIndex = candidate;
                }
            }
            else if (layout == Settings::Layout::List &&
                touch.py >= 66 && touch.py < 66 + APP_COUNT * 18 &&
                touch.px >= 10 && touch.px <= 310)
            {
                selectedIndex = (static_cast<int>(touch.py) - 66) / 18;
            }
            else if (layout == Settings::Layout::Grid)
            {
                const int rows = Settings::Current().gridRows;
                const int capacity = 4 * rows;
                const int first = (selectedIndex / capacity) * capacity;
                const int column = (static_cast<int>(touch.px) - 10) / 77;
                const int row = (static_cast<int>(touch.py) - 64) / 53;
                const int candidate = first + row * 4 + column;
                if (column >= 0 && column < 4 && row >= 0 && row < rows &&
                    candidate >= 0 && candidate < APP_COUNT)
                    selectedIndex = candidate;
            }
        }
        else if (touchDown && launcherTouchTracking)
        {
            const int dx = touch.px - launcherTouchLastX;
            const int dy = touch.py - launcherTouchLastY;
            launcherTouchLastX = touch.px;
            launcherTouchLastY = touch.py;
            if (std::abs(touch.px - launcherTouchStartX) > 12 ||
                std::abs(touch.py - launcherTouchStartY) > 12)
                launcherTouchDragged = true;

            if (layout == Settings::Layout::Regular && launcherTouchDragged)
            {
                const float step = TILE_W + TileGap();
                const float maxScroll = static_cast<float>(APP_COUNT - 3);
                const float dragOffset = static_cast<float>(touch.px - launcherTouchStartX) / step;
                menuScroll = launcherTouchStartScroll - dragOffset;
                if (menuScroll < 0.0f) menuScroll = 0.0f;
                if (menuScroll > maxScroll) menuScroll = maxScroll;

                // Keep the focused item near the carousel's center while the
                // content itself follows the finger continuously.
                int focused = static_cast<int>(menuScroll + 1.0f);
                if (focused < 0) focused = 0;
                if (focused >= APP_COUNT) focused = APP_COUNT - 1;
                selectedIndex = focused;
            }
            else if (layout != Settings::Layout::Regular)
            {
                launcherSwipeAccumX += dx;
                launcherSwipeAccumY += dy;
                if (layout == Settings::Layout::List)
                {
                    while (launcherSwipeAccumY <= -18 && selectedIndex < APP_COUNT - 1)
                    {
                        ++selectedIndex;
                        launcherSwipeAccumY += 18;
                    }
                    while (launcherSwipeAccumY >= 18 && selectedIndex > 0)
                    {
                        --selectedIndex;
                        launcherSwipeAccumY -= 18;
                    }
                }
            }
        }
        else if (!touchDown && launcherTouchTracking)
        {
            // Finger released: snap to the nearest sensible carousel position.
            // TouchHitApp() will reject the release if this was a drag.
            if (layout == Settings::Layout::Regular && launcherTouchDragged)
            {
                int focused = static_cast<int>(menuScroll + 1.5f);
                if (focused < 0) focused = 0;
                if (focused >= APP_COUNT) focused = APP_COUNT - 1;
                selectedIndex = focused;
            }
            launcherTouchTracking = false;
        }

        if (layout == Settings::Layout::Regular)
        {
            if ((pressed & (KEY_LEFT | KEY_L)) && selectedIndex > 0) --selectedIndex;
            if ((pressed & (KEY_RIGHT | KEY_R)) && selectedIndex < APP_COUNT - 1) ++selectedIndex;
        }
        else if (layout == Settings::Layout::List)
        {
            if ((pressed & (KEY_UP | KEY_LEFT | KEY_L)) && selectedIndex > 0) --selectedIndex;
            if ((pressed & (KEY_DOWN | KEY_RIGHT | KEY_R)) && selectedIndex < APP_COUNT - 1) ++selectedIndex;
        }
        else
        {
            if ((pressed & (KEY_LEFT | KEY_L)) && selectedIndex > 0) --selectedIndex;
            if ((pressed & (KEY_RIGHT | KEY_R)) && selectedIndex < APP_COUNT - 1) ++selectedIndex;
            const int rows = Settings::Current().gridRows;
            if (rows > 1 && (pressed & KEY_UP) && selectedIndex >= 4) selectedIndex -= 4;
            if (rows > 1 && (pressed & KEY_DOWN) && selectedIndex + 4 < APP_COUNT) selectedIndex += 4;
        }
        return static_cast<App>(selectedIndex);
    }

    void Draw(App selected, int animationFrame)
    {
        const int selectedId = static_cast<int>(selected);
        const int firstVisible = FirstVisible(selectedId);
        const UI::Palette& palette = UI::Colors();
        const Settings::Layout layout = Settings::Current().layout;
        if (layout == Settings::Layout::List)
        {
            UI::SetStereoDepth(0.0f);
            UI::FillRect(0, 0, 320, 240, palette.background);
            UI::DrawThemeBackground(false);
            UI::SetStereoDepth(0.65f);
            UI::DrawText("APPLICATIONS", 16, 24, 0.48f, palette.muted);
            UI::SetStereoDepth(1.0f);
            UI::DrawText("Choose an app", 16, 42, 0.72f, palette.ink);
            for (int i = 0; i < APP_COUNT; ++i)
            {
                UI::SetStereoDepth(1.5f);
                const float y = 66.0f + i * 18.0f;
                if (i == selectedId) UI::DrawSelection(10, y - 2, 300, 17);
                UI::FillRect(15, y, 16, 15, colors[i]);
                UI::SetStereoDepth(2.2f);
                DrawListIcon(i, 23.0f, y + 7.0f, colors[i]);
                UI::SetStereoDepth(1.8f);
                UI::DrawText(names[i], 40, y + 1, 0.43f, i == selectedId ? palette.panel : palette.ink);
                UI::DrawText(descriptions[i], 154, y + 2, 0.31f, i == selectedId ? palette.panel : palette.muted);
            }
            UI::SetStereoDepth(0.6f);
            UI::DrawText("UP/DOWN Select   A Open", 16, 232, 0.34f, palette.muted);
            return;
        }
        if (layout == Settings::Layout::Grid)
        {
            const int rows = Settings::Current().gridRows;
            const int capacity = 4 * rows;
            const int first = (selectedId / capacity) * capacity;
            UI::SetStereoDepth(0.0f);
            UI::FillRect(0, 0, 320, 240, palette.background);
            UI::DrawThemeBackground(false);
            UI::SetStereoDepth(0.65f);
            UI::DrawText("APPLICATION GRID", 16, 24, 0.48f, palette.muted);
            UI::SetStereoDepth(1.0f);
            UI::DrawText("Choose an app", 16, 42, 0.72f, palette.ink);
            for (int slot = 0; slot < capacity && first + slot < APP_COUNT; ++slot)
            {
                const int appIndex = first + slot;
                const int column = slot % 4;
                const int row = slot / 4;
                const float x = 10.0f + column * 77.0f;
                const float y = 64.0f + row * 53.0f;
                const bool active = appIndex == selectedId;
                UI::SetStereoDepth(1.4f);
                UI::FillRect(x, y, 72, 49, active ? palette.accent : palette.panel);
                UI::SetStereoDepth(2.1f);
                UI::FillRect(x + 18, y + 3, 36, 27, colors[appIndex]);
                char letter[2] = { names[appIndex][0], '\0' };
                UI::SetStereoDepth(2.6f);
                UI::DrawCenteredText(letter, x + 36, y + 8, 0.76f, C2D_Color32(255,255,255,255));
                UI::DrawCenteredText(names[appIndex], x + 36, y + 34, 0.34f, active ? palette.panel : palette.ink);
            }
            UI::SetStereoDepth(0.6f);
            UI::DrawText("D-PAD Select   A Open", 16, 232, 0.34f, palette.muted);
            return;
        }


        if (!pageIndicatorReady)
        {
            menuScroll = static_cast<float>(firstVisible);
            pageIndicatorReady = true;
        }
        if (!launcherTouchTracking || !launcherTouchDragged)
        {
            if (Settings::Current().animations)
                menuScroll += (static_cast<float>(firstVisible) - menuScroll) * 0.22f;
            else
                menuScroll = static_cast<float>(firstVisible);
        }

        const float targetX = TILE_X + (selectedId - menuScroll) *
            (TILE_W + TileGap()) + TILE_W / 2.0f;
        if (Settings::Current().animations)
            pageIndicatorX += (targetX - pageIndicatorX) * 0.24f;
        else
            pageIndicatorX = targetX;
        UI::SetStereoDepth(0.0f);
        UI::FillRect(0, 0, 320, 240, palette.background);
        UI::DrawThemeBackground(false);
        UI::SetStereoDepth(0.65f);
        UI::DrawText("YOUR 3DS, MORE USEFUL", 16, 24, 0.48f, palette.muted);
        UI::SetStereoDepth(1.0f);
        UI::DrawText("Choose an app", 16, 43, 0.78f, palette.ink);

        for (int appIndex = 0; appIndex < APP_COUNT; ++appIndex)
        {
            const float x = TILE_X + (appIndex - menuScroll) * (TILE_W + TileGap());
            if (x <= -TILE_W || x >= 320.0f)
                continue;
            const bool active = appIndex == selectedId;

            const float bob = active && Settings::Current().animations ?
                std::sin(static_cast<float>(animationFrame) * 0.075f) * 1.2f : 0.0f;
            UI::SetStereoDepth(1.3f);
            UI::FillRect(x, TILE_Y + bob, TILE_W, TILE_H, active ? palette.accent : palette.panel);

            UI::SetStereoDepth(1.8f);
            UI::FillRect(x + 18, TILE_Y + 10 + bob, TILE_W - 36, 42, colors[appIndex]);
            const float iconX = x + TILE_W / 2.0f;
            const float iconY = TILE_Y + 31.0f + bob;
            const u32 iconInk = C2D_Color32(255, 255, 255, 235);
            UI::SetStereoDepth(2.5f);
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
                UI::FillRect(iconX - 1, iconY - 14, 4, 22, iconInk);
                UI::DrawLine(iconX + 1, iconY - 14, iconX + 10, iconY - 9, 4.0f, iconInk);
                UI::DrawLine(iconX + 10, iconY - 9, iconX + 10, iconY - 3, 4.0f, iconInk);
                UI::FillRect(iconX - 9, iconY + 5, 12, 6, iconInk);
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
                UI::FillRect(iconX - 14, iconY - 4, 28, 19, iconInk);
                UI::DrawLine(iconX - 8, iconY - 4, iconX - 8, iconY - 13, 3.0f, iconInk);
                UI::DrawLine(iconX - 8, iconY - 13, iconX + 8, iconY - 13, 3.0f, iconInk);
                UI::DrawLine(iconX + 8, iconY - 13, iconX + 8, iconY - 4, 3.0f, iconInk);
                UI::FillRect(iconX - 10, iconY + 1, 20, 2, colors[appIndex]);
                UI::FillRect(iconX - 2, iconY + 6, 4, 5, colors[appIndex]);
            }
            else if (appIndex == 6) // crisp, geometrically centered help mark
            {
                UI::DrawLine(iconX - 10, iconY - 7, iconX - 8, iconY - 13, 3.4f, iconInk);
                UI::DrawLine(iconX - 8, iconY - 13, iconX + 8, iconY - 13, 3.4f, iconInk);
                UI::DrawLine(iconX + 8, iconY - 13, iconX + 10, iconY - 6, 3.4f, iconInk);
                UI::DrawLine(iconX + 10, iconY - 6, iconX, iconY + 3, 3.4f, iconInk);
                UI::FillRect(iconX - 2, iconY + 9, 4, 4, iconInk);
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
            UI::SetStereoDepth(2.0f);
            UI::DrawCenteredText(names[appIndex], x + TILE_W / 2, TILE_Y + 62 + bob,
                0.43f, active ? palette.panel : palette.ink);
        }

        UI::SetStereoDepth(1.5f);
        UI::FillRect(pageIndicatorX - 17, 188, 34, 3, palette.accent);
        for (int dot = 0; dot < APP_COUNT; ++dot)
            UI::FillRect(120.0f + dot * 11.0f, 196, dot == selectedId ? 7.0f : 5.0f,
                5.0f, dot == selectedId ? palette.accentDark : palette.line);
        UI::SetStereoDepth(0.6f);
        UI::FillRect(16, 205, 288, 1, palette.line);
        UI::DrawText("Swipe left/right or tap an app", 16, 216, 0.40f, palette.muted);
        UI::DrawText("A Open   START/X Quit", 184, 216, 0.34f, palette.muted);
    }
}
