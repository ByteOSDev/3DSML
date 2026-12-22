#include "modules.hpp"
#include "settings.hpp"
#include "ui.hpp"

#include <dirent.h>
#include <sys/stat.h>
#include <sys/statvfs.h>
#include <cstdio>
#include <cstring>

namespace
{
    constexpr int MAX_ENTRIES = 12;
    constexpr int MAX_QUEUE = 4;
    constexpr int VIEW_BROWSER = 0;
    constexpr int VIEW_STORAGE = 1;
    constexpr int VIEW_QUEUE = 2;

    struct Entry
    {
        char name[48];
        bool directory;
        u64 size;
    };

    Entry entries[MAX_ENTRIES] = {};
    int entryCount = 0;
    int selectedEntry = 0;
    int yacmView = VIEW_BROWSER;
    bool directoryLoaded = false;
    bool ciaOnly = false;
    bool directoriesFirst = true;
    char currentPath[192] = "sdmc:/";
    char queuedFiles[MAX_QUEUE][192] = {};
    int queueCount = 0;
    char statusMessage[64] = "Ready";
    int settingsSection = 0;
    int settingsItem = 0;

    void CopyString(char* destination, unsigned capacity, const char* source)
    {
        if (!destination || capacity == 0)
            return;
        std::snprintf(destination, capacity, "%s", source ? source : "");
    }

    void SetStatus(const char* value)
    {
        std::snprintf(statusMessage, sizeof(statusMessage), "%s", value);
    }

    bool IsCia(const char* name)
    {
        const size_t length = std::strlen(name);
        if (length < 4)
            return false;
        const char* extension = name + length - 4;
        return (extension[0] == '.' && (extension[1] == 'c' || extension[1] == 'C') &&
            (extension[2] == 'i' || extension[2] == 'I') &&
            (extension[3] == 'a' || extension[3] == 'A'));
    }

    void BuildChildPath(char* output, unsigned outputSize, const char* path, const char* name)
    {
        if (!output || outputSize == 0)
            return;
        const size_t pathLength = std::strlen(path);
        const size_t separatorLength = pathLength > 0 && path[pathLength - 1] == '/' ? 0 : 1;
        const size_t available = outputSize - 1;
        const size_t pathCopy = pathLength < available ? pathLength : available;
        std::memcpy(output, path, pathCopy);
        size_t written = pathCopy;
        if (written < available && separatorLength)
            output[written++] = '/';
        const size_t nameAvailable = available - written;
        const size_t nameLength = std::strlen(name);
        const size_t nameCopy = nameLength < nameAvailable ? nameLength : nameAvailable;
        std::memcpy(output + written, name, nameCopy);
        output[written + nameCopy] = '\0';
    }

    bool ComesBefore(const Entry& left, const Entry& right)
    {
        if (directoriesFirst && left.directory != right.directory)
            return left.directory;
        return std::strcmp(left.name, right.name) < 0;
    }

    void SortEntries()
    {
        for (int i = 1; i < entryCount; ++i)
        {
            Entry current = entries[i];
            int position = i;
            while (position > 0 && ComesBefore(current, entries[position - 1]))
            {
                entries[position] = entries[position - 1];
                --position;
            }
            entries[position] = current;
        }
    }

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
                char child[256] = {};
                BuildChildPath(child, sizeof(child), path, item->d_name);
                struct stat info = {};
                const bool statSucceeded = stat(child, &info) == 0;
                const bool isDirectory = statSucceeded && S_ISDIR(info.st_mode);
                if (ciaOnly && !isDirectory && !IsCia(item->d_name))
                    continue;

                std::snprintf(entries[entryCount].name, sizeof(entries[entryCount].name),
                    "%.*s", static_cast<int>(sizeof(entries[entryCount].name) - 1),
                    item->d_name);
                entries[entryCount].directory = isDirectory;
                entries[entryCount].size = statSucceeded && !isDirectory ?
                    static_cast<u64>(info.st_size) : 0;
                ++entryCount;
            }
            closedir(directory);
        }
        SortEntries();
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

    void QueueSelected()
    {
        if (selectedEntry >= entryCount || entries[selectedEntry].directory)
            return;
        if (!IsCia(entries[selectedEntry].name))
        {
            SetStatus("Only CIA files enter the queue");
            return;
        }
        if (queueCount >= MAX_QUEUE)
        {
            SetStatus("Queue full");
            return;
        }
        BuildChildPath(queuedFiles[queueCount], sizeof(queuedFiles[queueCount]),
            currentPath, entries[selectedEntry].name);
        ++queueCount;
        SetStatus("CIA added to install queue");
    }

    void EnterSelected()
    {
        if (selectedEntry >= entryCount)
            return;
        if (!entries[selectedEntry].directory)
        {
            QueueSelected();
            return;
        }
        const size_t length = std::strlen(currentPath);
        if (length + std::strlen(entries[selectedEntry].name) + 2 >= sizeof(currentPath))
        {
            SetStatus("Path is too long");
            return;
        }
        if (currentPath[length - 1] != '/')
            std::strcat(currentPath, "/");
        std::strcat(currentPath, entries[selectedEntry].name);
        LoadDirectory(currentPath);
    }

    void FormatSize(u64 bytes, char* output, unsigned outputSize)
    {
        if (bytes >= 1024 * 1024)
            std::snprintf(output, outputSize, "%llu MB",
                static_cast<unsigned long long>(bytes / (1024 * 1024)));
        else if (bytes >= 1024)
            std::snprintf(output, outputSize, "%llu KB",
                static_cast<unsigned long long>(bytes / 1024));
        else
            std::snprintf(output, outputSize, "%llu B",
                static_cast<unsigned long long>(bytes));
    }

    void DrawTabs(const UI::Palette& colors, int active)
    {
        UI::DrawButton("BROWSER", 16, 68, 92, active == VIEW_BROWSER);
        UI::DrawButton("STORAGE", 114, 68, 92, active == VIEW_STORAGE);
        UI::DrawButton("QUEUE", 212, 68, 92, active == VIEW_QUEUE);
        UI::FillRect(16, 96, 288, 1, colors.line);
    }

    void DrawBrowser(const char* path)
    {
        const UI::Palette& colors = UI::Colors();
        UI::DrawText(path, 16, 101, 0.40f, colors.accentDark);
        UI::DrawText(ciaOnly ? "CIA filter on" : "All files", 220, 101, 0.38f, colors.muted);
        for (int i = 0; i < entryCount; ++i)
        {
            const float y = 120.0f + i * 9.0f;
            if (i == selectedEntry)
                UI::FillRect(14, y - 2, 292, 11, colors.accent);
            char size[20] = {};
            FormatSize(entries[i].size, size, sizeof(size));
            UI::DrawText(entries[i].directory ? ">" : " ", 18, y, 0.38f,
                i == selectedEntry ? colors.panel : colors.muted);
            UI::DrawText(entries[i].name, 30, y, 0.38f,
                i == selectedEntry ? colors.panel : colors.ink);
            if (!entries[i].directory)
                UI::DrawText(size, 246, y, 0.34f,
                    i == selectedEntry ? colors.panel : colors.muted);
        }
        if (entryCount == 0)
            UI::DrawText(ciaOnly ? "No CIA files here" : "No readable entries", 22, 125,
                0.46f, colors.muted);
        UI::DrawText("A Open/Queue  B Back  X Refresh  Y CIA", 16, 219, 0.36f, colors.muted);
    }

    void DrawStorage()
    {
        const UI::Palette& colors = UI::Colors();
        struct statvfs info = {};
        if (statvfs("sdmc:/", &info) != 0)
        {
            UI::DrawText("Storage information unavailable", 20, 120, 0.48f, colors.muted);
            return;
        }
        const u64 total = static_cast<u64>(info.f_blocks) * info.f_frsize;
        const u64 free = static_cast<u64>(info.f_bfree) * info.f_frsize;
        char totalText[24] = {};
        char freeText[24] = {};
        FormatSize(total, totalText, sizeof(totalText));
        FormatSize(free, freeText, sizeof(freeText));
        UI::DrawText("SD card overview", 20, 119, 0.55f, colors.ink);
        UI::DrawText("Total", 20, 148, 0.42f, colors.muted);
        UI::DrawText(totalText, 170, 148, 0.52f, colors.ink);
        UI::DrawText("Free", 20, 174, 0.42f, colors.muted);
        UI::DrawText(freeText, 170, 174, 0.52f, colors.ink);
        UI::DrawText("This view reads metadata only; no scan is cached.", 20, 204,
            0.38f, colors.muted);
    }

    void DrawQueue()
    {
        const UI::Palette& colors = UI::Colors();
        UI::DrawText("Install queue foundation", 20, 119, 0.55f, colors.ink);
        UI::DrawText("Selected CIA files are staged here for a future", 20, 143,
            0.38f, colors.muted);
        UI::DrawText("validated installer workflow.", 20, 157, 0.38f, colors.muted);
        for (int i = 0; i < queueCount; ++i)
        {
            const char* slash = std::strrchr(queuedFiles[i], '/');
            UI::DrawText(slash ? slash + 1 : queuedFiles[i], 22, 177 + i * 10,
                0.38f, colors.ink);
        }
        if (queueCount == 0)
            UI::DrawText("Queue is empty", 22, 178, 0.42f, colors.muted);
        UI::DrawText("No installation is performed in this build.", 20, 219,
            0.36f, colors.accentDark);
    }

    void DrawSettings(const UI::Palette& colors)
    {
        UI::DrawButton("GENERAL", 16, 68, 92, settingsSection == 0);
        UI::DrawButton("THEMES", 114, 68, 92, settingsSection == 1);
        UI::DrawButton("LAUNCHER", 212, 68, 92, settingsSection == 2);
        UI::FillRect(16, 96, 288, 1, colors.line);
        if (settingsSection == 0)
        {
            UI::DrawText("Animations", 22, 119, 0.48f, colors.muted);
            UI::DrawText(Settings::Current().animations ? "On" : "Off", 22, 140,
                0.62f, settingsItem == 0 ? colors.accentDark : colors.ink);
            UI::DrawText("Disable motion for a calmer interface", 22, 164,
                0.38f, colors.muted);
            UI::DrawText("Reset preferences", 22, 191, 0.48f, colors.muted);
            UI::DrawText("A Toggle / Reset   X Reset now", 22, 219, 0.36f, colors.accentDark);
        }
        else if (settingsSection == 1)
        {
            UI::DrawText("Active theme", 22, 119, 0.48f, colors.muted);
            UI::DrawText(Settings::ThemeName(), 22, 143, 0.68f, colors.ink);
            UI::DrawText("A or L/R cycles the low-memory palettes", 22, 170,
                0.38f, colors.muted);
            UI::DrawText("Themes apply across every module", 22, 193,
                0.38f, colors.muted);
            UI::DrawText("A Change   B Back", 22, 219, 0.36f, colors.accentDark);
        }
        else
        {
            UI::DrawText("Launcher layout", 22, 119, 0.48f, colors.muted);
            UI::DrawText("Five fixed modules", 22, 143, 0.62f, colors.ink);
            UI::DrawText("Reordering and visibility controls are next.", 22, 171,
                0.40f, colors.muted);
            UI::DrawText("The stable order protects O3DS navigation muscle memory.", 22, 193,
                0.35f, colors.muted);
            UI::DrawText("L/R Section   B Back", 22, 219, 0.36f, colors.accentDark);
        }
    }
}

namespace Modules
{
    void DrawTop(Launcher::App app, const char* path)
    {
        const UI::Palette& colors = UI::Colors();
        if (app == Launcher::App::YACM)
        {
            UI::DrawText("YACM", 18, 48, 0.86f, colors.ink);
            UI::DrawText("Yet Another CIA Manager", 18, 81, 0.48f, colors.muted);
            UI::DrawText(path, 18, 111, 0.42f, colors.accentDark);
            UI::DrawText(statusMessage, 18, 142, 0.50f, colors.ink);
            UI::DrawText("L/R View   B Back", 18, 211, 0.40f, colors.accentDark);
            return;
        }
        UI::DrawText(Launcher::Name(app), 18, 48, 0.86f, colors.ink);
        UI::DrawText(Launcher::Description(app), 18, 83, 0.48f, colors.muted);
        UI::FillRect(18, 116, 364, 1, colors.line);
        UI::DrawText("3DS Multipurpose Loader", 18, 142, 0.62f, colors.ink);
        UI::DrawText("v0.2.0 development build", 18, 169, 0.45f, colors.muted);
        UI::DrawText("B Back", 18, 211, 0.40f, colors.accentDark);
    }

    void Draw(Launcher::App app, const char* path)
    {
        const UI::Palette& colors = UI::Colors();
        UI::FillRect(0, 0, 320, 240, colors.background);
        if (app == Launcher::App::YACM)
        {
            if (!directoryLoaded)
                LoadDirectory(path);
            DrawTabs(colors, yacmView);
            if (yacmView == VIEW_BROWSER)
                DrawBrowser(path);
            else if (yacmView == VIEW_STORAGE)
                DrawStorage();
            else
                DrawQueue();
            return;
        }
        if (app == Launcher::App::Settings)
        {
            DrawSettings(colors);
            return;
        }
        UI::DrawText("This module is planned for a later v0.2 release slice.", 18, 40,
            0.48f, colors.ink);
        UI::DrawText("Shared launcher, theme, and storage foundations are ready.", 18, 66,
            0.38f, colors.muted);
        UI::DrawText("B Back to launcher", 18, 216, 0.40f, colors.accentDark);
    }

    Launcher::App Update(Launcher::App app, u32 pressed, bool touchPressed,
        const touchPosition& touch, char* path, unsigned pathSize)
    {
        if (app == Launcher::App::YACM)
        {
            if (std::strcmp(currentPath, path) != 0)
            {
                std::snprintf(currentPath, sizeof(currentPath), "%s", path);
                directoryLoaded = false;
            }
            if (!directoryLoaded)
                LoadDirectory(currentPath);
            if (pressed & KEY_LEFT) yacmView = (yacmView + 2) % 3;
            if (pressed & KEY_RIGHT) yacmView = (yacmView + 1) % 3;
            if (touchPressed && touch.py >= 68 && touch.py < 96)
                yacmView = touch.px < 108 ? VIEW_BROWSER : touch.px < 210 ? VIEW_STORAGE : VIEW_QUEUE;
            if (yacmView == VIEW_BROWSER)
            {
                if (pressed & KEY_UP && selectedEntry > 0) --selectedEntry;
                if (pressed & KEY_DOWN && selectedEntry + 1 < entryCount) ++selectedEntry;
                if (pressed & KEY_X)
                    LoadDirectory(currentPath);
                if (pressed & KEY_Y)
                {
                    ciaOnly = !ciaOnly;
                    LoadDirectory(currentPath);
                    SetStatus(ciaOnly ? "CIA filter enabled" : "CIA filter disabled");
                }
                if (pressed & KEY_L)
                {
                    directoriesFirst = !directoriesFirst;
                    SortEntries();
                }
                if (touchPressed && touch.py >= 112 && touch.py < 220)
                {
                    selectedEntry = (static_cast<int>(touch.py) - 112) / 9;
                    if (selectedEntry < entryCount)
                        EnterSelected();
                }
                else if (pressed & KEY_A)
                    EnterSelected();
                if (pressed & KEY_B)
                {
                    if (std::strcmp(currentPath, "sdmc:/") != 0)
                        ParentDirectory();
                    else
                        return Launcher::App::Count;
                }
                CopyString(path, pathSize, currentPath);
            }
            else if (pressed & KEY_B)
                yacmView = VIEW_BROWSER;
            if (touchPressed && touch.py >= 220 && touch.px < 160)
                return Launcher::App::Count;
            return app;
        }
        if (app == Launcher::App::Settings)
        {
            if (pressed & KEY_LEFT) settingsSection = (settingsSection + 2) % 3;
            if (pressed & KEY_RIGHT) settingsSection = (settingsSection + 1) % 3;
            if (touchPressed && touch.py >= 68 && touch.py < 96)
                settingsSection = touch.px < 108 ? 0 : touch.px < 210 ? 1 : 2;
            if (pressed & KEY_UP && settingsItem > 0) --settingsItem;
            if (pressed & KEY_DOWN && settingsItem < 1) ++settingsItem;
            if (settingsSection == 1 && (pressed & (KEY_A | KEY_L | KEY_R)))
            {
                if (pressed & KEY_L) Settings::PreviousTheme();
                else Settings::NextTheme();
                Settings::Save();
            }
            if (settingsSection == 1 && touchPressed && touch.py >= 112 && touch.py < 160)
            {
                Settings::NextTheme();
                Settings::Save();
            }
            if (settingsSection == 0 && (pressed & KEY_A))
            {
                if (settingsItem == 0)
                    Settings::SetAnimations(!Settings::Current().animations);
                else
                    Settings::Reset();
                Settings::Save();
            }
            if (pressed & KEY_X)
            {
                Settings::Reset();
                SetStatus("Preferences reset");
            }
        }
        if (pressed & KEY_B || (touchPressed && touch.py >= 220 && touch.px < 160))
            return Launcher::App::Count;
        return app;
    }
}
