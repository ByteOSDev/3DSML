#include "modules.hpp"
#include "settings.hpp"
#include "ui.hpp"

#include <dirent.h>
#include <sys/stat.h>
#include <cstdio>
#include <cstring>

namespace
{
    constexpr int MAX_ENTRIES = 12;
    struct Entry { char name[48]; bool directory; };
    Entry entries[MAX_ENTRIES] = {};
    int entryCount = 0;
    int selectedEntry = 0;
    char currentPath[192] = "sdmc:/";
    bool directoryLoaded = false;

    void LoadDirectory(const char* path)
    {
        entryCount = 0;
        selectedEntry = 0;
        DIR* directory = opendir(path);
        if (directory)
        {
            while (entryCount < MAX_ENTRIES)
            {
                dirent* item = readdir(directory);
                if (!item)
                    break;
                if (item->d_name[0] == '.')
                    continue;
                std::snprintf(entries[entryCount].name, sizeof(entries[entryCount].name),
                    "%.*s", static_cast<int>(sizeof(entries[entryCount].name) - 1),
                    item->d_name);
                char child[256] = {};
                std::strncpy(child, path, sizeof(child) - 1);
                child[sizeof(child) - 1] = '\0';
                size_t childLength = std::strlen(child);
                if (childLength + 1 < sizeof(child) && child[childLength - 1] != '/')
                    child[childLength++] = '/';
                child[childLength] = '\0';
                if (childLength + 1 < sizeof(child))
                {
                    const size_t available = sizeof(child) - childLength - 1;
                    const size_t nameLength = std::strlen(item->d_name);
                    const size_t copyLength = nameLength < available ? nameLength : available;
                    std::memcpy(child + childLength, item->d_name, copyLength);
                    child[childLength + copyLength] = '\0';
                }
                struct stat info = {};
                entries[entryCount].directory = stat(child, &info) == 0 &&
                    S_ISDIR(info.st_mode);
                ++entryCount;
            }
            closedir(directory);
        }
        directoryLoaded = true;
    }

    void ParentDirectory()
    {
        if (std::strcmp(currentPath, "sdmc:/") == 0)
            return;
        char* slash = std::strrchr(currentPath, '/');
        if (slash == currentPath + 5)
            slash[1] = '\0';
        else if (slash)
            *slash = '\0';
        LoadDirectory(currentPath);
    }

    void EnterSelected()
    {
        if (selectedEntry >= entryCount || !entries[selectedEntry].directory)
            return;
        const size_t length = std::strlen(currentPath);
        if (length + std::strlen(entries[selectedEntry].name) + 2 >= sizeof(currentPath))
            return;
        if (currentPath[length - 1] != '/')
            std::strcat(currentPath, "/");
        std::strcat(currentPath, entries[selectedEntry].name);
        LoadDirectory(currentPath);
    }

    void DrawYacm(const char* path)
    {
        const UI::Palette& colors = UI::Colors();
        UI::FillRect(0, 0, 320, 240, colors.background);
        UI::DrawText("YACM", 16, 16, 0.82f, colors.ink);
        UI::DrawText("SD card browser foundation", 16, 44, 0.45f, colors.muted);
        UI::FillRect(16, 67, 288, 1, colors.line);
        UI::DrawText(path, 16, 75, 0.40f, colors.accentDark);
        for (int i = 0; i < entryCount; ++i)
        {
            const float y = 97.0f + i * 10.0f;
            if (i == selectedEntry)
                UI::FillRect(14, y - 2, 292, 12, colors.accent);
            UI::DrawText(entries[i].directory ? ">" : " ", 19, y, 0.40f,
                i == selectedEntry ? colors.panel : colors.muted);
            UI::DrawText(entries[i].name, 32, y, 0.40f,
                i == selectedEntry ? colors.panel : colors.ink);
        }
        if (entryCount == 0)
            UI::DrawText("No readable entries", 22, 107, 0.48f, colors.muted);
        UI::DrawText("A Open    B Back    X Refresh", 16, 216, 0.40f, colors.muted);
    }
}

namespace Modules
{
    void Draw(Launcher::App app, const char* path)
    {
        if (app == Launcher::App::YACM)
        {
            if (!directoryLoaded)
                LoadDirectory(path);
            DrawYacm(path);
            return;
        }
        const UI::Palette& colors = UI::Colors();
        UI::FillRect(0, 0, 320, 240, colors.background);
        UI::DrawText(Launcher::Name(app), 18, 24, 0.85f, colors.ink);
        UI::DrawText(Launcher::Description(app), 18, 54, 0.48f, colors.muted);
        UI::FillRect(18, 91, 284, 1, colors.line);
        if (app == Launcher::App::Settings)
        {
            UI::DrawText("Theme", 20, 111, 0.48f, colors.muted);
            UI::DrawText(Settings::ThemeName(), 20, 132, 0.65f, colors.ink);
            UI::DrawText("L/R Change", 205, 132, 0.40f, colors.accentDark);
            UI::DrawText("Animations", 20, 158, 0.48f, colors.muted);
            UI::DrawText(Settings::Current().animations ? "On" : "Off", 20, 179,
                0.65f, colors.ink);
            UI::DrawText("A Toggle  X Reset", 156, 179, 0.40f, colors.accentDark);
        }
        else
        {
            UI::DrawText("This module is next in the v0.2.0 plan.", 18, 116,
                0.48f, colors.ink);
            UI::DrawText("Shared launcher and settings foundations", 18, 141,
                0.40f, colors.muted);
        }
        UI::DrawText("B Back to launcher", 18, 210, 0.43f, colors.accentDark);
    }

    Launcher::App Update(Launcher::App app, u32 pressed, bool touchPressed,
        const touchPosition& touch, char* path, unsigned pathSize)
    {
        if (app == Launcher::App::YACM)
        {
            if (!directoryLoaded)
                LoadDirectory(path);
            if (pressed & KEY_UP && selectedEntry > 0) --selectedEntry;
            if (pressed & KEY_DOWN && selectedEntry + 1 < entryCount) ++selectedEntry;
            if (pressed & KEY_X) LoadDirectory(path);
            if ((pressed & KEY_A) || (touchPressed && touch.py >= 95 && touch.py < 215))
            {
                if (touchPressed)
                    selectedEntry = (static_cast<int>(touch.py) - 95) / 10;
                EnterSelected();
                std::strncpy(path, currentPath, pathSize - 1);
                path[pathSize - 1] = '\0';
            }
            if (pressed & KEY_B)
            {
                if (std::strcmp(currentPath, "sdmc:/") != 0)
                    ParentDirectory();
                else
                    return Launcher::App::Count;
                std::strncpy(path, currentPath, pathSize - 1);
                path[pathSize - 1] = '\0';
            }
            return app;
        }
        if (app == Launcher::App::Settings)
        {
            if (touchPressed && touch.py >= 105 && touch.py < 145)
                Settings::NextTheme();
            if (touchPressed && touch.py >= 150 && touch.py < 195)
                Settings::SetAnimations(!Settings::Current().animations);
            if (pressed & KEY_LEFT) Settings::PreviousTheme();
            if (pressed & KEY_RIGHT) Settings::NextTheme();
            if (pressed & KEY_A) Settings::SetAnimations(!Settings::Current().animations);
            if (pressed & KEY_X) Settings::Reset();
            if (pressed & (KEY_LEFT | KEY_RIGHT | KEY_A | KEY_X)) Settings::Save();
        }
        if (pressed & KEY_B)
            return Launcher::App::Count;
        return app;
    }
}
