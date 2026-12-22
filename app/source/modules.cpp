#include "modules.hpp"
#include "audio_decoder.hpp"
#include "settings.hpp"
#include "ui.hpp"

#include <dirent.h>
#include <3ds/applets/swkbd.h>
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
    bool installConfirm = false;
    char statusMessage[64] = "Ready";
    int settingsSection = 0;
    int settingsItem = 0;

    struct SimpleEntry
    {
        char name[48];
        u64 size;
    };
    constexpr int MAX_SIMPLE_ENTRIES = 12;
    SimpleEntry musicEntries[MAX_SIMPLE_ENTRIES] = {};
    int musicEntryCount = 0;
    int musicSelected = 0;
    bool musicLoaded = false;
    char musicQueue[4][48] = {};
    int musicQueueCount = 0;
    SimpleEntry noteEntries[MAX_SIMPLE_ENTRIES] = {};
    int noteEntryCount = 0;
    int noteSelected = 0;
    bool notesLoaded = false;
    bool noteOpen = false;
    bool noteDrawing = false;
    struct DrawingPoint { u16 x; u16 y; };
    DrawingPoint drawingPoints[256] = {};
    int drawingPointCount = 0;
    int powerSelected = 0;
    char powerMessage[64] = "Choose an action";
    u8 installBuffer[32 * 1024] = {};
    u8* wavAllocation = nullptr;
    u32 wavAllocationSize = 0;
    ndspWaveBuf wavBuffer = {};
    bool ndspReady = false;
    char musicMessage[64] = "Select a 16-bit PCM WAV to play";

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

    bool InstallCia(const char* path)
    {
        FILE* file = std::fopen(path, "rb");
        if (!file)
        {
            SetStatus("CIA could not be opened");
            return false;
        }
        Handle ciaHandle = 0;
        Result result = AM_StartCiaInstall(MEDIATYPE_SD, &ciaHandle);
        if (R_FAILED(result))
        {
            std::fclose(file);
            std::snprintf(statusMessage, sizeof(statusMessage),
                "CIA install start failed: 0x%08lX", static_cast<unsigned long>(result));
            return false;
        }
        u64 offset = 0;
        bool success = true;
        while (true)
        {
            const size_t read = std::fread(installBuffer, 1, sizeof(installBuffer), file);
            if (read == 0)
            {
                if (std::ferror(file))
                    success = false;
                break;
            }
            u32 written = 0;
            result = FSFILE_Write(ciaHandle, &written, offset, installBuffer,
                static_cast<u32>(read), 0);
            if (R_FAILED(result) || written != read)
            {
                success = false;
                break;
            }
            offset += written;
        }
        std::fclose(file);
        if (!success)
        {
            AM_CancelCIAInstall(ciaHandle);
            svcCloseHandle(ciaHandle);
            SetStatus("CIA data write failed");
            return false;
        }
        result = AM_FinishCiaInstall(ciaHandle);
        svcCloseHandle(ciaHandle);
        if (R_FAILED(result))
        {
            std::snprintf(statusMessage, sizeof(statusMessage),
                "CIA install failed: 0x%08lX", static_cast<unsigned long>(result));
            return false;
        }
        SetStatus("CIA installed successfully");
        return true;
    }

    void BuildChildPath(char* output, unsigned outputSize, const char* path, const char* name);

    u16 ReadU16(const u8* data)
    {
        return static_cast<u16>(data[0] | (data[1] << 8));
    }

    u32 ReadU32(const u8* data)
    {
        return static_cast<u32>(data[0] | (data[1] << 8) |
            (data[2] << 16) | (data[3] << 24));
    }

    void StopWav()
    {
        if (ndspReady)
            ndspChnWaveBufClear(0);
        if (wavAllocation)
            linearFree(wavAllocation);
        wavAllocation = nullptr;
        wavAllocationSize = 0;
        wavBuffer = {};
        if (ndspReady)
        {
            ndspExit();
            ndspReady = false;
        }
    }

    bool PlayWav(const char* path)
    {
        AudioDecoder::Stop();
        StopWav();
        struct stat info = {};
        if (stat(path, &info) != 0 || info.st_size <= 44 || info.st_size > 2 * 1024 * 1024)
        {
            std::snprintf(musicMessage, sizeof(musicMessage),
                "WAV must be between 44 B and 2 MB");
            return false;
        }
        const u32 fileSize = static_cast<u32>(info.st_size);
        wavAllocation = static_cast<u8*>(linearAlloc(fileSize));
        wavAllocationSize = wavAllocation ? fileSize : 0;
        if (!wavAllocation)
        {
            std::snprintf(musicMessage, sizeof(musicMessage), "Not enough audio memory");
            return false;
        }
        FILE* file = std::fopen(path, "rb");
        if (!file || std::fread(wavAllocation, 1, fileSize, file) != fileSize)
        {
            if (file)
                std::fclose(file);
            StopWav();
            std::snprintf(musicMessage, sizeof(musicMessage), "Could not read WAV");
            return false;
        }
        std::fclose(file);
        if (std::memcmp(wavAllocation, "RIFF", 4) != 0 ||
            std::memcmp(wavAllocation + 8, "WAVE", 4) != 0)
        {
            StopWav();
            std::snprintf(musicMessage, sizeof(musicMessage), "Not a RIFF WAV file");
            return false;
        }

        u16 channels = 0;
        u16 bits = 0;
        u16 format = 0;
        u32 sampleRate = 0;
        u32 dataOffset = 0;
        u32 dataSize = 0;
        u32 offset = 12;
        while (offset + 8 <= fileSize)
        {
            const u8* chunk = wavAllocation + offset;
            const u32 chunkSize = ReadU32(chunk + 4);
            const u32 next = offset + 8 + chunkSize + (chunkSize & 1);
            if (next > fileSize)
                break;
            if (std::memcmp(chunk, "fmt ", 4) == 0 && chunkSize >= 16)
            {
                format = ReadU16(chunk + 8);
                channels = ReadU16(chunk + 10);
                sampleRate = ReadU32(chunk + 12);
                bits = ReadU16(chunk + 22);
            }
            else if (std::memcmp(chunk, "data", 4) == 0)
            {
                dataOffset = offset + 8;
                dataSize = chunkSize;
            }
            offset = next;
        }
        if (format != 1 || bits != 16 || (channels != 1 && channels != 2) ||
            sampleRate == 0 || dataOffset == 0 || dataSize == 0 ||
            dataOffset + dataSize > fileSize)
        {
            StopWav();
            std::snprintf(musicMessage, sizeof(musicMessage),
                "Only 16-bit PCM WAV is supported");
            return false;
        }
        if (R_FAILED(ndspInit()))
        {
            StopWav();
            std::snprintf(musicMessage, sizeof(musicMessage), "Audio service unavailable");
            return false;
        }
        ndspReady = true;
        ndspChnReset(0);
        ndspChnSetInterp(0, NDSP_INTERP_LINEAR);
        ndspChnSetRate(0, static_cast<float>(sampleRate));
        ndspChnSetFormat(0, channels == 1 ? NDSP_FORMAT_MONO_PCM16 : NDSP_FORMAT_STEREO_PCM16);
        float mix[12] = {};
        mix[0] = 1.0f;
        mix[1] = 1.0f;
        ndspChnSetMix(0, mix);
        DSP_FlushDataCache(wavAllocation + dataOffset, dataSize);
        wavBuffer.data_vaddr = wavAllocation + dataOffset;
        wavBuffer.nsamples = dataSize / (2 * channels);
        ndspChnWaveBufAdd(0, &wavBuffer);
        std::snprintf(musicMessage, sizeof(musicMessage), "Playing 16-bit PCM WAV");
        return true;
    }

    void ActivateMusicSelection()
    {
        if (musicSelected >= musicEntryCount)
            return;
        char path[192] = {};
        BuildChildPath(path, sizeof(path), "sdmc:/music", musicEntries[musicSelected].name);
        const char* dot = std::strrchr(musicEntries[musicSelected].name, '.');
        if (dot && (std::strcmp(dot, ".wav") == 0 || std::strcmp(dot, ".WAV") == 0))
        {
            PlayWav(path);
            return;
        }
        if (dot && ((std::strcmp(dot, ".ogg") == 0 || std::strcmp(dot, ".OGG") == 0) ||
            (std::strcmp(dot, ".mp3") == 0 || std::strcmp(dot, ".MP3") == 0)))
        {
            StopWav();
            AudioDecoder::Play(path);
            std::snprintf(musicMessage, sizeof(musicMessage), "%s", AudioDecoder::Message());
            return;
        }
        if (musicQueueCount >= 4)
        {
            std::snprintf(musicMessage, sizeof(musicMessage), "Music queue full");
            return;
        }
        std::snprintf(musicQueue[musicQueueCount], sizeof(musicQueue[musicQueueCount]),
            "%s", musicEntries[musicSelected].name);
        ++musicQueueCount;
        std::snprintf(musicMessage, sizeof(musicMessage),
            "Queued; decoder not enabled for this format");
    }

    bool HasAudioExtension(const char* name)
    {
        const char* dot = std::strrchr(name, '.');
        if (!dot)
            return false;
        return std::strcmp(dot, ".mp3") == 0 || std::strcmp(dot, ".MP3") == 0 ||
            std::strcmp(dot, ".wav") == 0 || std::strcmp(dot, ".WAV") == 0 ||
            std::strcmp(dot, ".ogg") == 0 || std::strcmp(dot, ".OGG") == 0 ||
            std::strcmp(dot, ".m4a") == 0 || std::strcmp(dot, ".M4A") == 0;
    }

    void LoadSimpleFiles(const char* path, SimpleEntry* output, int* count,
        bool (*accept)(const char*))
    {
        *count = 0;
        DIR* directory = opendir(path);
        if (!directory)
            return;
        while (*count < MAX_SIMPLE_ENTRIES)
        {
            dirent* item = readdir(directory);
            if (!item)
                break;
            if (item->d_name[0] == '.' || !accept(item->d_name))
                continue;
            char child[256] = {};
            BuildChildPath(child, sizeof(child), path, item->d_name);
            struct stat info = {};
            const bool statSucceeded = stat(child, &info) == 0;
            std::snprintf(output[*count].name, sizeof(output[*count].name), "%.*s",
                static_cast<int>(sizeof(output[*count].name) - 1), item->d_name);
            output[*count].size = statSucceeded ? static_cast<u64>(info.st_size) : 0;
            ++*count;
        }
        closedir(directory);
    }

    bool IsNoteFile(const char* name)
    {
        const char* dot = std::strrchr(name, '.');
        return dot && (std::strcmp(dot, ".txt") == 0 || std::strcmp(dot, ".md") == 0 ||
            std::strcmp(dot, ".TXT") == 0 || std::strcmp(dot, ".MD") == 0 ||
            std::strcmp(dot, ".draw") == 0 || std::strcmp(dot, ".DRAW") == 0);
    }

    void LoadMusic()
    {
        LoadSimpleFiles("sdmc:/music", musicEntries, &musicEntryCount, HasAudioExtension);
        musicSelected = 0;
        musicLoaded = true;
    }

    void EnsureNotesDirectory()
    {
        mkdir("sdmc:/3ds", 0777);
        mkdir("sdmc:/3ds/3DSML", 0777);
        mkdir("sdmc:/3ds/3DSML/notes", 0777);
    }

    void LoadNotes()
    {
        EnsureNotesDirectory();
        LoadSimpleFiles("sdmc:/3ds/3DSML/notes", noteEntries, &noteEntryCount, IsNoteFile);
        noteSelected = noteEntryCount > 0 ? noteSelected < noteEntryCount ? noteSelected : noteEntryCount - 1 : 0;
        notesLoaded = true;
    }

    void CreateNote()
    {
        EnsureNotesDirectory();
        char path[192] = {};
        for (int index = 1; index < 100; ++index)
        {
            std::snprintf(path, sizeof(path), "sdmc:/3ds/3DSML/notes/note-%02d.txt", index);
            FILE* file = std::fopen(path, "rb");
            if (file)
            {
                std::fclose(file);
                continue;
            }
            file = std::fopen(path, "wb");
            if (file)
                std::fclose(file);
            SetStatus("Created a blank note");
            LoadNotes();
            return;
        }
        SetStatus("Note limit reached");
    }

    void OpenSelectedNote()
    {
        if (noteSelected < noteEntryCount)
        {
            const char* dot = std::strrchr(noteEntries[noteSelected].name, '.');
            noteDrawing = dot && (std::strcmp(dot, ".draw") == 0 ||
                std::strcmp(dot, ".DRAW") == 0);
            if (noteDrawing)
            {
                drawingPointCount = 0;
                char path[192] = {};
                BuildChildPath(path, sizeof(path), "sdmc:/3ds/3DSML/notes",
                    noteEntries[noteSelected].name);
                FILE* file = std::fopen(path, "rb");
                if (file)
                {
                    u16 storedCount = 0;
                    std::fread(&storedCount, sizeof(storedCount), 1, file);
                    drawingPointCount = storedCount < 256 ? storedCount : 256;
                    std::fread(drawingPoints, sizeof(DrawingPoint), drawingPointCount, file);
                    std::fclose(file);
                }
            }
            noteOpen = true;
        }
    }

    void SaveDrawing()
    {
        if (!noteDrawing || noteSelected >= noteEntryCount)
            return;
        char path[192] = {};
        BuildChildPath(path, sizeof(path), "sdmc:/3ds/3DSML/notes",
            noteEntries[noteSelected].name);
        FILE* file = std::fopen(path, "wb");
        if (!file)
        {
            SetStatus("Could not save drawing");
            return;
        }
        const u16 count = static_cast<u16>(drawingPointCount);
        std::fwrite(&count, sizeof(count), 1, file);
        std::fwrite(drawingPoints, sizeof(DrawingPoint), drawingPointCount, file);
        std::fclose(file);
        SetStatus("Drawing saved");
    }

    void CreateDrawing()
    {
        EnsureNotesDirectory();
        char path[192] = {};
        for (int index = 1; index < 100; ++index)
        {
            std::snprintf(path, sizeof(path), "sdmc:/3ds/3DSML/notes/drawing-%02d.draw", index);
            FILE* file = std::fopen(path, "rb");
            if (file)
            {
                std::fclose(file);
                continue;
            }
            file = std::fopen(path, "wb");
            if (file)
            {
                const u16 count = 0;
                std::fwrite(&count, sizeof(count), 1, file);
                std::fclose(file);
            }
            SetStatus("Created a drawing note");
            LoadNotes();
            return;
        }
        SetStatus("Drawing limit reached");
    }

    void EditSelectedNote()
    {
        if (noteSelected >= noteEntryCount || noteDrawing)
            return;
        char path[192] = {};
        BuildChildPath(path, sizeof(path), "sdmc:/3ds/3DSML/notes",
            noteEntries[noteSelected].name);
        char text[2048] = {};
        FILE* file = std::fopen(path, "rb");
        if (file)
        {
            std::fread(text, 1, sizeof(text) - 1, file);
            std::fclose(file);
        }
        SwkbdState keyboard = {};
        swkbdInit(&keyboard, SWKBD_TYPE_NORMAL, 2, -1);
        swkbdSetHintText(&keyboard, "Write your note");
        swkbdSetInitialText(&keyboard, text);
        swkbdSetButton(&keyboard, SWKBD_BUTTON_LEFT, "Cancel", false);
        swkbdSetButton(&keyboard, SWKBD_BUTTON_RIGHT, "Save", true);
        const SwkbdButton result = swkbdInputText(&keyboard, text, sizeof(text));
        if (result == SWKBD_BUTTON_RIGHT)
        {
            file = std::fopen(path, "wb");
            if (file)
            {
                std::fwrite(text, 1, std::strlen(text), file);
                std::fclose(file);
                SetStatus("Note saved");
                LoadNotes();
            }
            else
                SetStatus("Could not save note");
        }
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
        UI::DrawText("CIA install queue", 20, 119, 0.55f, colors.ink);
        UI::DrawText(installConfirm ? "Press A again to install the first item" :
            "A Install first   X Clear queue", 20, 143, 0.38f, colors.muted);
        for (int i = 0; i < queueCount; ++i)
        {
            const char* slash = std::strrchr(queuedFiles[i], '/');
            UI::DrawText(slash ? slash + 1 : queuedFiles[i], 22, 177 + i * 10,
                0.38f, colors.ink);
        }
        if (queueCount == 0)
            UI::DrawText("Queue is empty", 22, 178, 0.42f, colors.muted);
        UI::DrawText("B Browser   YACM validates each CIA through AM", 20, 219,
            0.34f, colors.accentDark);
    }

    void DrawMusic(const UI::Palette& colors)
    {
        UI::DrawText("Music library", 18, 18, 0.70f, colors.ink);
        UI::DrawText("SD:/music", 18, 46, 0.42f, colors.accentDark);
        UI::DrawText("A Queue   X Refresh   B Back", 16, 219, 0.36f, colors.muted);
        for (int i = 0; i < musicEntryCount; ++i)
        {
            const float y = 75.0f + i * 11.0f;
            if (i == musicSelected)
                UI::FillRect(14, y - 2, 292, 13, colors.accent);
            UI::DrawText(musicEntries[i].name, 22, y, 0.42f,
                i == musicSelected ? colors.panel : colors.ink);
        }
        if (musicEntryCount == 0)
        {
            UI::DrawText("No supported audio files found.", 20, 92, 0.46f, colors.muted);
            UI::DrawText("Create SD:/music and add MP3/WAV/OGG/M4A files.", 20, 116,
                0.36f, colors.muted);
        }
        UI::DrawText(musicMessage, 20, 174, 0.38f, colors.muted);
        UI::DrawText(musicQueueCount == 0 ? "Queue empty" : "Queue ready",
            20, 187, 0.42f, colors.accentDark);
    }

    void DrawNotes(const UI::Palette& colors)
    {
        if (noteOpen)
        {
            if (noteDrawing)
            {
                UI::DrawText("Drawing note", 18, 18, 0.70f, colors.ink);
                UI::DrawText(noteEntries[noteSelected].name, 18, 47, 0.42f,
                    colors.accentDark);
                for (int i = 0; i < drawingPointCount; ++i)
                    UI::FillRect(drawingPoints[i].x, drawingPoints[i].y, 3, 3, colors.accent);
                UI::DrawText("Touch to draw   B Save and close", 16, 219, 0.36f,
                    colors.accentDark);
                return;
            }
            UI::DrawText("Note preview", 18, 18, 0.70f, colors.ink);
            UI::DrawText(noteEntries[noteSelected].name, 18, 47, 0.42f, colors.accentDark);
            char path[192] = {};
            BuildChildPath(path, sizeof(path), "sdmc:/3ds/3DSML/notes",
                noteEntries[noteSelected].name);
            FILE* file = std::fopen(path, "rb");
            if (file)
            {
                char line[64] = {};
                int lineNumber = 0;
                while (lineNumber < 10 && std::fgets(line, sizeof(line), file))
                {
                    line[sizeof(line) - 1] = '\0';
                    const size_t length = std::strlen(line);
                    if (length > 0 && line[length - 1] == '\n')
                        line[length - 1] = '\0';
                    UI::DrawText(line, 20, 76 + lineNumber * 11, 0.38f, colors.ink);
                    ++lineNumber;
                }
                std::fclose(file);
                if (lineNumber == 0)
                    UI::DrawText("Blank note", 20, 80, 0.42f, colors.muted);
            }
            UI::DrawText("A Edit   B Notes", 16, 219, 0.36f, colors.accentDark);
            return;
        }
        UI::DrawText("Notes", 18, 18, 0.70f, colors.ink);
        UI::DrawText("SD:/3ds/3DSML/notes", 18, 46, 0.40f, colors.accentDark);
        for (int i = 0; i < noteEntryCount; ++i)
        {
            const float y = 78.0f + i * 13.0f;
            if (i == noteSelected)
                UI::FillRect(14, y - 2, 292, 15, colors.accent);
            UI::DrawText(noteEntries[i].name, 22, y, 0.44f,
                i == noteSelected ? colors.panel : colors.ink);
        }
        if (noteEntryCount == 0)
            UI::DrawText("No notes yet. Press X to create one.", 20, 90, 0.46f, colors.muted);
        UI::DrawText("A Open   X Text   Y Draw   B Back", 16, 219, 0.34f, colors.muted);
    }

    void DrawPower(const UI::Palette& colors)
    {
        const char* actions[5] = { "Power off", "Restart", "Sleep", "HB Launcher", "Back" };
        UI::DrawText("Power menu", 18, 18, 0.70f, colors.ink);
        UI::DrawText("System actions are guarded until hardware validation.", 18, 47,
            0.38f, colors.muted);
        for (int i = 0; i < 5; ++i)
        {
            const float y = 78.0f + i * 23.0f;
            if (i == powerSelected)
                UI::FillRect(16, y - 3, 288, 21, colors.accent);
            UI::DrawText(actions[i], 28, y, 0.48f,
                i == powerSelected ? colors.panel : colors.ink);
        }
        UI::DrawText(powerMessage, 18, 219, 0.36f, colors.accentDark);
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
        if (app == Launcher::App::Music)
        {
            UI::DrawText("Music", 18, 48, 0.86f, colors.ink);
            UI::DrawText("Library and playback foundation", 18, 82, 0.48f, colors.muted);
            UI::DrawText(musicLoaded ? "Library scanned" : "Library ready to scan", 18, 116,
                0.45f, colors.accentDark);
            UI::DrawText("Playback is gated until codec benchmarks", 18, 150,
                0.40f, colors.muted);
            UI::DrawText("B Back", 18, 211, 0.40f, colors.accentDark);
            return;
        }
        if (app == Launcher::App::Notes)
        {
            UI::DrawText("Notes", 18, 48, 0.86f, colors.ink);
            UI::DrawText("Text-note storage and preview foundation", 18, 82, 0.45f, colors.muted);
            UI::DrawText(notesLoaded ? "Notes folder scanned" : "Notes folder ready", 18, 116,
                0.45f, colors.accentDark);
            UI::DrawText("Editing and drawing canvas are next", 18, 150,
                0.40f, colors.muted);
            UI::DrawText("B Back", 18, 211, 0.40f, colors.accentDark);
            return;
        }
        if (app == Launcher::App::Power)
        {
            UI::DrawText("Power", 18, 48, 0.86f, colors.ink);
            UI::DrawText("Safe console action menu", 18, 82, 0.48f, colors.muted);
            UI::DrawText("Actions require physical-console validation", 18, 119,
                0.42f, colors.accentDark);
            UI::DrawText("B Back", 18, 211, 0.40f, colors.accentDark);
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
        if (app == Launcher::App::Music)
        {
            if (!musicLoaded)
                LoadMusic();
            DrawMusic(colors);
            return;
        }
        if (app == Launcher::App::Notes)
        {
            if (!notesLoaded)
                LoadNotes();
            DrawNotes(colors);
            return;
        }
        if (app == Launcher::App::Power)
        {
            DrawPower(colors);
            return;
        }
        UI::DrawText("This module is planned for a later v0.2 release slice.", 18, 40,
            0.48f, colors.ink);
        UI::DrawText("Shared launcher, theme, and storage foundations are ready.", 18, 66,
            0.38f, colors.muted);
        UI::DrawText("B Back to launcher", 18, 216, 0.40f, colors.accentDark);
    }

    Launcher::App Update(Launcher::App app, u32 pressed, bool touchPressed,
        bool touchDown, const touchPosition& touch, char* path, unsigned pathSize)
    {
        AudioDecoder::Update();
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
            else
            {
                if (pressed & KEY_X)
                {
                    queueCount = 0;
                    installConfirm = false;
                    SetStatus("Install queue cleared");
                }
                if (pressed & KEY_A)
                {
                    if (queueCount == 0)
                        SetStatus("Install queue is empty");
                    else if (!installConfirm)
                        installConfirm = true;
                    else if (InstallCia(queuedFiles[0]))
                    {
                        for (int index = 1; index < queueCount; ++index)
                            std::snprintf(queuedFiles[index - 1], sizeof(queuedFiles[index - 1]),
                                "%s", queuedFiles[index]);
                        --queueCount;
                        installConfirm = false;
                    }
                }
                if (pressed & KEY_B)
                {
                    installConfirm = false;
                    yacmView = VIEW_BROWSER;
                }
            }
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
        if (app == Launcher::App::Music)
        {
            if (!musicLoaded)
                LoadMusic();
            if (pressed & KEY_UP && musicSelected > 0) --musicSelected;
            if (pressed & KEY_DOWN && musicSelected + 1 < musicEntryCount) ++musicSelected;
            if (pressed & KEY_X)
                LoadMusic();
            if (pressed & KEY_A)
                ActivateMusicSelection();
            if (touchPressed && touch.py >= 72 && touch.py < 210)
            {
                musicSelected = (static_cast<int>(touch.py) - 72) / 11;
                if (musicSelected < musicEntryCount)
                    ActivateMusicSelection();
            }
        }
        if (app == Launcher::App::Notes)
        {
            if (!notesLoaded)
                LoadNotes();
            if (noteOpen)
            {
                if (noteDrawing && touchDown && touch.py < 215 && drawingPointCount < 256)
                {
                    drawingPoints[drawingPointCount++] = {
                        static_cast<u16>(touch.px), static_cast<u16>(touch.py) };
                }
                if (noteDrawing && (pressed & KEY_X))
                    drawingPointCount = 0;
                if (pressed & KEY_A)
                    EditSelectedNote();
                if (pressed & KEY_B)
                {
                    if (noteDrawing)
                        SaveDrawing();
                    noteOpen = false;
                    noteDrawing = false;
                    return app;
                }
            }
            else
            {
                if (pressed & KEY_UP && noteSelected > 0) --noteSelected;
                if (pressed & KEY_DOWN && noteSelected + 1 < noteEntryCount) ++noteSelected;
                if (pressed & KEY_X)
                    CreateNote();
                if (pressed & KEY_Y)
                    CreateDrawing();
                if (pressed & KEY_A)
                    OpenSelectedNote();
                if (touchPressed && touch.py >= 72 && touch.py < 210)
                {
                    noteSelected = (static_cast<int>(touch.py) - 72) / 13;
                    if (noteSelected < noteEntryCount)
                        OpenSelectedNote();
                }
            }
        }
        if (app == Launcher::App::Power)
        {
            if (pressed & KEY_UP && powerSelected > 0) --powerSelected;
            if (pressed & KEY_DOWN && powerSelected < 4) ++powerSelected;
            if (pressed & KEY_A)
            {
                if (powerSelected == 4)
                    return Launcher::App::Count;
                if (powerSelected == 0)
                {
                    const Result result = PTMSYSM_ShutdownAsync(0);
                    if (R_SUCCEEDED(result))
                        return Launcher::App::Count;
                    std::snprintf(powerMessage, sizeof(powerMessage), "Shutdown failed: 0x%08lX",
                        static_cast<unsigned long>(result));
                }
                else if (powerSelected == 1)
                {
                    const Result result = PTMSYSM_RebootAsync(0);
                    if (R_SUCCEEDED(result))
                        return Launcher::App::Count;
                    std::snprintf(powerMessage, sizeof(powerMessage), "Restart failed: 0x%08lX",
                        static_cast<unsigned long>(result));
                }
                else if (powerSelected == 2)
                {
                    PtmWakeEvents wakeEvents = {};
                    const Result result = APT_SleepSystem(&wakeEvents);
                    std::snprintf(powerMessage, sizeof(powerMessage),
                        R_SUCCEEDED(result) ? "Sleep returned normally" : "Sleep failed: 0x%08lX",
                        static_cast<unsigned long>(result));
                }
                else
                {
                    constexpr u64 HOMEbrew_LAUNCHER_LOADER = 0x000400000F800100ULL;
                    Result result = APT_PrepareToDoApplicationJump(0,
                        HOMEbrew_LAUNCHER_LOADER, MEDIATYPE_SD);
                    if (R_SUCCEEDED(result))
                    {
                        u8 hmac[0x20] = {};
                        result = APT_DoApplicationJump(nullptr, 0, hmac);
                    }
                    if (R_FAILED(result))
                        std::snprintf(powerMessage, sizeof(powerMessage),
                            "HB Launcher handoff failed: 0x%08lX",
                            static_cast<unsigned long>(result));
                    else
                        return Launcher::App::Count;
                }
            }
            if (touchPressed && touch.py >= 72 && touch.py < 205)
            {
                powerSelected = (static_cast<int>(touch.py) - 72) / 23;
                if (powerSelected > 4) powerSelected = 4;
            }
        }
        if (pressed & KEY_B || (touchPressed && touch.py >= 220 && touch.px < 160))
        {
            if (app == Launcher::App::Music)
            {
                StopWav();
                AudioDecoder::Stop();
            }
            return Launcher::App::Count;
        }
        return app;
    }

    void Shutdown()
    {
        StopWav();
        AudioDecoder::Shutdown();
    }
}
