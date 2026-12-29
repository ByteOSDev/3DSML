#include "modules.hpp"
#include "audio_decoder.hpp"
#include "audio_backend.hpp"
#include "settings.hpp"
#include "network.hpp"
#include "http_client.hpp"
#include "ui.hpp"
#include "theme_assets.hpp"
#include "imported_theme_prefs.hpp"
#include "theme_qr.hpp"
#include "music_metadata.hpp"
#include "title_database.hpp"

#include <dirent.h>
#include <archive.h>
#include <archive_entry.h>
#include <algorithm>
#include <cmath>
#include <3ds/applets/swkbd.h>
#include <arpa/inet.h>
#include <fcntl.h>
#include <netinet/in.h>
#include <sys/stat.h>
#include <sys/statvfs.h>
#include <sys/socket.h>
#include <unistd.h>
#include <ctime>
#include <cstddef>
#include <cerrno>
#include <cstdlib>
#include <cstdio>
#include <cstring>
#include <strings.h>

namespace
{
    constexpr int MAX_QUEUE = 4;
    constexpr int VIEW_BROWSER = 0;
    constexpr int VIEW_TITLES = 1;
    constexpr int VIEW_STORAGE = 2;
    constexpr int VIEW_QUEUE = 3;
    constexpr int VIEW_TRANSFER = 4;
    constexpr int VIEW_QR = 5;
    constexpr int VIEW_START = 6;

    struct Entry
    {
        char name[96];
        bool directory;
        u64 size;
    };

    Entry* entries = nullptr;
    int entryCapacity = 0;
    int entryCount = 0;
    int selectedEntry = 0;
    int entryScroll = 0;
    int yacmView = VIEW_START;
    int yacmStartSelection = 0;
    bool directoryLoaded = false;
    bool ciaOnly = false;
    bool hideNumericTitles = false;
    bool directoriesFirst = true;
    char currentPath[192] = "sdmc:/";
    char queuedFiles[MAX_QUEUE][192] = {};
    int queueCount = 0;
    struct InstalledTitle
    {
        u64 titleId;
        u64 size;
        u16 version;
        u32 type;
        char productCode[24];
    };
    constexpr int MAX_INSTALLED_TITLES = 128;
    InstalledTitle installedTitles[MAX_INSTALLED_TITLES] = {};
    int installedTitleCount = 0;
    int selectedTitle = 0;
    int titleScroll = 0;
    bool titlesLoaded = false;
    char qrResult[241] = {};
    bool qrHasResult = false;
    bool qrAwaitingConfirm = false;
    char qrStatus[64] = "Ready to scan";
    bool titleDetails = false;
    bool installConfirm = false;
    bool installAllConfirm = false;
    bool installActive = false;
    enum class ActionMenu { None, Note, Cia, File, Title };
    ActionMenu actionMenu = ActionMenu::None;
    int actionSelection = 0;
    bool actionConfirm = false;
    char statusMessage[64] = "Ready";
    int settingsSection = 0;
    int settingsItem = 0;
    bool settingsResetConfirm = false;
    int updaterSelection = 0;
    bool updatePrompt = false;
    bool reinstallPrompt = false;
    bool updateRestartPrompt = false;
    bool networkRepairOpen = false;
    bool networkRepairChecked = false;
    bool networkRepairClockOk = false;
    bool networkRepairCaPresent = false;
    bool networkRepairCaMalformed = false;
    unsigned networkRepairCaCount = 0;
    u64 networkRepairCaSize = 0;
    int networkRepairHelp = 0;
    char networkRepairDate[40] = "Not checked";
    bool themeManagerOpen = false;
    bool themeDeleteConfirm = false;
    char importedThemeNames[16][48] = {};
    int importedThemeCount = 0;
    int importedThemeSelected = 0;
    int importedThemeScroll = 0;
    int themeAssignTarget = 8; // 0-7 = module, 8 = global

    struct SimpleEntry
    {
        char name[48];
        char path[224];
        char title[64];
        char artist[48];
        u64 size;
        MusicMetadata::Track metadata;
        bool metadataLoaded;
    };
    constexpr int MAX_SIMPLE_ENTRIES = 12;
    constexpr int MAX_MUSIC_ENTRIES = 64;
    constexpr int MAX_MUSIC_QUEUE = 16;
    constexpr int MAX_MUSIC_FAVORITES = 64;
    SimpleEntry musicEntries[MAX_MUSIC_ENTRIES] = {};
    int musicEntryCount = 0;
    int musicSelected = 0;
    int musicScroll = 0;
    float musicScrollPosition = 0.0f;
    unsigned musicMarqueeTick = 0;
    unsigned musicTopMarqueeTick = 0;
    bool musicLoaded = false;
    constexpr unsigned MAX_MUSIC_SCAN_DEPTH = 6;
    DIR* musicScanDirectories[MAX_MUSIC_SCAN_DEPTH] = {};
    char musicScanPaths[MAX_MUSIC_SCAN_DEPTH][224] = {};
    unsigned musicScanDepth = 0;
    unsigned musicScanVisited = 0;
    bool musicScanActive = false;
    char musicQueue[MAX_MUSIC_QUEUE][224] = {};
    int musicQueueCount = 0;
    int musicQueueSelected = 0;
    bool musicQueueOpen = false;
    char musicFavorites[MAX_MUSIC_FAVORITES][224] = {};
    int musicFavoriteCount = 0;
    char musicRecent[10][224] = {};
    int musicRecentCount = 0;
    bool musicRecentOpen = false;
    bool musicShuffle = false;
    int musicRepeatMode = 0;
    int musicVolume = 8;
    int musicTheme = 0;
    char musicArtworkTrack[224] = {};
    char musicArtworkRgbPath[224] = {};
    char musicCurrentPath[224] = {};
    u32 wavDataOffset = 0;
    u32 wavDataSize = 0;
    u16 wavChannels = 2;
    SimpleEntry noteEntries[MAX_SIMPLE_ENTRIES] = {};
    int noteEntryCount = 0;
    int noteSelected = 0;
    int noteScroll = 0;
    bool notesLoaded = false;
    bool noteOpen = false;
    bool noteDrawing = false;
    struct DrawingPoint { u16 x; u16 y; };
    constexpr u16 STROKE_BREAK = 0xFFFF;
    DrawingPoint drawingPoints[512] = {};
    int drawingPointCount = 0;
    bool drawingWasDown = false;
    int powerSelected = 0;
    char powerMessage[64] = "Choose an action";
    u8 installBuffer[32 * 1024] = {};
    u8* wavAllocation = nullptr;
    u32 wavAllocationSize = 0;
    ndspWaveBuf wavBuffer = {};
    bool ndspReady = false;
    char musicMessage[64] = "Select WAV, OGG, MP3, or BCSTM audio";
    char themeMusicPath[224] = {};
    bool themeMusicActive = false;
    bool themePrefsLoadedForAudio = false;
    bool wasMusicModule = false;
    bool musicPaused = false;
    enum class MusicAudioPrompt { None, Setup, OpenDspRequired, DumpGuide };
    MusicAudioPrompt musicAudioPrompt = MusicAudioPrompt::None;
    bool musicAudioSetupPrompted = false;
    char musicPendingPath[224] = {};
    constexpr const char* DEFAULT_UNISTORE_URL =
        "https://raw.githubusercontent.com/Universal-Team/db/master/docs/unistore/universal-db.unistore";
    char storeMessage[1024] = "Universal-DB ready";
    bool storeErrorPending = false;
    struct StoreOption
    {
        char label[56];
        char fileUrl[384];
        char size[16];
        u32 scriptOffset;
        u32 scriptLength;
        bool supported;
    };
    constexpr int MAX_STORE_OPTIONS = 8;
    struct StoreEntry
    {
        char title[40];
        char author[32];
        char version[20];
        StoreOption options[MAX_STORE_OPTIONS];
        int optionCount;
    };
    constexpr int MAX_STORE_ENTRIES = 96;
    StoreEntry storeEntries[MAX_STORE_ENTRIES] = {};
    int storeEntryCount = 0;
    constexpr int MAX_STORE_QUEUE = 16;
    int storeQueue[MAX_STORE_QUEUE] = {};
    int storeQueueCount = 0;
    int storeSelected = 0;
    int storeScroll = 0;
    bool storeLoaded = false;
    bool storeScanned = false;
    bool storeInstallPrompt = false;
    bool storeOptionsOpen = false;
    int storeOptionSelected = 0;
    int storeMenuSelection = 0;
    int storeView = 0; // 0 hub, 1 browse, 2 catalogs, 3 queue
    int storeQueueSelection = 0;
    int storeDownloadedFormat = 0;
    char storeDownloadedPath[224] = {};
    char storeDownloadedTitle[64] = {};
    char storePath[192] = "sdmc:/3ds/3DSML/store/universal-db-current.unistore";
    int helpSection = 0;
    constexpr u16 TRANSFER_PORT = 5050;
    constexpr u32 MAX_TRANSFER_SIZE = 16 * 1024 * 1024;

    void BuildChildPath(char* output, unsigned outputSize, const char* path, const char* name);
    bool IsCia(const char* name);
    bool DownloadStoreFile(const char* url, const char* outputPath);
    bool InstallCia(const char* path);

    void CopyString(char* destination, unsigned capacity, const char* source)
    {
        if (!destination || capacity == 0)
            return;
        std::snprintf(destination, capacity, "%s", source ? source : "");
    }

    void SetStatus(const char* value)
    {
        std::snprintf(statusMessage, sizeof(statusMessage), "%.63s", value);
    }

    void ScanNetworkRepair()
    {
        const std::time_t now = std::time(nullptr);
        const std::tm* local = std::localtime(&now);
        networkRepairClockOk = local && local->tm_year + 1900 >= 2024 &&
            local->tm_year + 1900 <= 2037;
        if (local)
            std::strftime(networkRepairDate, sizeof(networkRepairDate),
                "%Y-%m-%d %H:%M:%S", local);
        else
            std::snprintf(networkRepairDate, sizeof(networkRepairDate), "Unavailable");

        constexpr const char* caPath = "sdmc:/config/ssl/cacert.pem";
        struct stat info = {};
        networkRepairCaPresent = stat(caPath, &info) == 0 &&
            S_ISREG(info.st_mode) && info.st_size > 0;
        networkRepairCaSize = networkRepairCaPresent ?
            static_cast<u64>(info.st_size) : 0;
        networkRepairCaCount = 0;
        networkRepairCaMalformed = false;

        if (networkRepairCaPresent && networkRepairCaSize <= 4ULL * 1024ULL * 1024ULL)
        {
            FILE* file = std::fopen(caPath, "rb");
            if (!file)
                networkRepairCaMalformed = true;
            else
            {
                char line[512] = {};
                bool inside = false;
                unsigned blocks = 0;
                while (std::fgets(line, sizeof(line), file))
                {
                    if (std::strstr(line, "-----BEGIN CERTIFICATE-----"))
                    {
                        if (inside) networkRepairCaMalformed = true;
                        inside = true;
                    }
                    else if (std::strstr(line, "-----END CERTIFICATE-----"))
                    {
                        if (!inside) networkRepairCaMalformed = true;
                        else
                        {
                            ++blocks;
                            inside = false;
                        }
                    }
                }
                if (inside || blocks == 0) networkRepairCaMalformed = true;
                networkRepairCaCount = blocks;
                std::fclose(file);
            }
        }
        else if (networkRepairCaPresent)
            networkRepairCaMalformed = true;

        networkRepairChecked = true;
    }

    void DrawNetworkRepair(const UI::Palette& colors)
    {
        UI::DrawText("Network repair", 14, 8, 0.72f, colors.ink);
        if (networkRepairHelp == 1)
        {
            UI::DrawText("Clock synchronization", 14, 40, 0.52f, colors.accentDark);
            UI::DrawText("Open Rosalina:", 14, 73, 0.46f, colors.ink);
            UI::DrawText("L + DOWN + SELECT", 14, 97, 0.46f, colors.ink);
            UI::DrawText("Choose Miscellaneous options.", 14, 129, 0.39f, colors.ink);
            UI::DrawText("Select Update date and time via NTP.", 14, 153, 0.36f, colors.ink);
            UI::DrawText("Use your current UTC offset.", 14, 179, 0.39f, colors.muted);
            UI::DrawText("B  Back", 14, 219, 0.44f, colors.accentDark);
            return;
        }
        if (networkRepairHelp == 2)
        {
            UI::DrawText("CA bundle recovery", 14, 40, 0.52f, colors.accentDark);
            UI::DrawText("Expected file:", 14, 72, 0.43f, colors.muted);
            UI::DrawText("sdmc:/config/ssl/cacert.pem", 14, 97, 0.37f, colors.ink);
            UI::DrawText("Replace only from a trusted source.", 14, 133, 0.36f, colors.ink);
            UI::DrawText("Back up the old file first.", 14, 158, 0.40f, colors.ink);
            UI::DrawText("TLS verification is never bypassed.", 14, 184, 0.34f, colors.muted);
            UI::DrawText("B  Back", 14, 219, 0.44f, colors.accentDark);
            return;
        }

        UI::DrawText(networkRepairChecked ? networkRepairDate : "Clock: press A to scan",
            14, 39, 0.43f, colors.ink);
        if (networkRepairChecked)
            UI::DrawText(networkRepairClockOk ? "Clock date looks correct" :
                "Clock date looks incorrect; use Rosalina NTP", 14, 65, 0.36f,
                networkRepairClockOk ? colors.accentDark : colors.muted);
        if (!networkRepairChecked)
            UI::DrawText("CA bundle: not checked", 14, 101, 0.42f, colors.muted);
        else if (!networkRepairCaPresent)
            UI::DrawText("CA bundle: MISSING", 14, 101, 0.44f, colors.accentDark);
        else
        {
            char caLine[48] = {};
            std::snprintf(caLine, sizeof(caLine), "CA bundle: %s",
                networkRepairCaMalformed ? "INVALID FORMAT" : "found");
            UI::DrawText(caLine, 14, 101, 0.42f,
                networkRepairCaMalformed ? colors.accentDark : colors.ink);
            char countLine[48] = {};
            std::snprintf(countLine, sizeof(countLine), "%u PEM certificates",
                networkRepairCaCount);
            UI::DrawText(countLine, 14, 126, 0.42f, colors.ink);
            char sizeLine[48] = {};
            std::snprintf(sizeLine, sizeof(sizeLine), "File size: %lu KB",
                static_cast<unsigned long>((networkRepairCaSize + 512) / 1024));
            UI::DrawText(sizeLine, 14, 151, 0.42f, colors.muted);
        }
        UI::DrawText("A  Scan clock + CA file", 14, 177, 0.40f, colors.accentDark);
        UI::DrawText("X  Clock help   Y  CA help", 14, 199, 0.36f, colors.ink);
        UI::DrawText("B  Back", 14, 221, 0.38f, colors.muted);
    }
    void LoadImportedThemes()
    {
        importedThemeCount = importedThemeSelected = importedThemeScroll = 0;
        DIR* directory = opendir("sdmc:/3ds/3DSML/themes");
        if (!directory) return;
        struct dirent* item = nullptr;
        while ((item = readdir(directory)) && importedThemeCount < 16)
        {
            if (!item->d_name[0] || item->d_name[0] == '.') continue;
            char folder[224] = {};
            std::snprintf(folder, sizeof(folder), "sdmc:/3ds/3DSML/themes/%.47s", item->d_name);
            struct stat info = {};
            if (stat(folder, &info) != 0 || !S_ISDIR(info.st_mode)) continue;
            char sentinel[256] = {};
            std::snprintf(sentinel, sizeof(sentinel), "%s/.incomplete", folder);
            if (stat(sentinel, &info) == 0) continue;
            std::snprintf(importedThemeNames[importedThemeCount++], 48, "%.47s", item->d_name);
        }
        closedir(directory);
        for (int i = 0; i < importedThemeCount; ++i)
            for (int j = i + 1; j < importedThemeCount; ++j)
                if (std::strcmp(importedThemeNames[i], importedThemeNames[j]) > 0)
                {
                    char temp[48] = {};
                    std::memcpy(temp, importedThemeNames[i], 48);
                    std::memcpy(importedThemeNames[i], importedThemeNames[j], 48);
                    std::memcpy(importedThemeNames[j], temp, 48);
                }
    }

    bool DeleteImportedTheme(int index)
    {
        if (index < 0 || index >= importedThemeCount) return false;
        char folder[224] = {};
        std::snprintf(folder, sizeof(folder), "sdmc:/3ds/3DSML/themes/%.47s", importedThemeNames[index]);
        const char* names[] = {".incomplete","body_LZ.bin","music.bcstm","preview.png","background_top.png",
            "background_bottom.png","background_top.rgb565","background_bottom.rgb565","preview.rgb565","theme.ini"};
        for (unsigned i = 0; i < sizeof(names)/sizeof(names[0]); ++i)
        {
            char path[256] = {};
            std::snprintf(path, sizeof(path), "%s/%s", folder, names[i]);
            std::remove(path);
        }
        const bool removed = rmdir(folder) == 0;
        ImportedThemePrefs::ClearReferences(importedThemeNames[index]);
        LoadImportedThemes();
        return removed;
    }

    void ImportAnemoneTheme()
    {
        char url[256] = {}, error[112] = {};
        UI::DrawLoadingScreen("Anemone import", "Opening outer camera");
        if (!ThemeQR::ScanHttpsUrl(url, sizeof(url), error, sizeof(error)))
        {
            SetStatus(error);
            return;
        }
        mkdir("sdmc:/3ds", 0777);
        mkdir("sdmc:/3ds/3DSML", 0777);
        mkdir("sdmc:/3ds/3DSML/themes", 0777);
        const char* zipPath = "sdmc:/3ds/3DSML/theme-import.zip";
        UI::DrawLoadingScreen("Anemone import", "Downloading theme ZIP");
        if (!DownloadStoreFile(url, zipPath))
        {
            SetStatus(storeMessage);
            std::remove(zipPath);
            return;
        }
        char output[224] = {};
        bool found = false;
        for (unsigned slot = 1; slot <= 99; ++slot)
        {
            std::snprintf(output, sizeof(output), "sdmc:/3ds/3DSML/themes/Anemone Theme %02u", slot);
            struct stat info = {};
            if (stat(output, &info) != 0) { found = true; break; }
        }
        if (!found)
        {
            SetStatus("Theme storage is full");
            std::remove(zipPath);
            return;
        }
        UI::DrawLoadingScreen("Anemone import", "Validating theme archive");
        const char* folderName = std::strrchr(output, '/');
        folderName = folderName ? folderName + 1 : "Anemone Theme";
        const bool imported = ThemeAssets::ImportAnemoneZip(zipPath, output, folderName,
            url, error, sizeof(error));
        std::remove(zipPath);
        if (!imported) SetStatus(error);
        else { LoadImportedThemes(); SetStatus("Anemone theme imported"); }
    }


    struct TransferProgressState { unsigned long long lastBytes=0; u64 lastTime=0; double bytesPerSecond=0.0; };

    void DrawStoreTransferProgress(const char*, u32 downloaded, u32 total, unsigned etaSeconds)
    {
        const UI::Palette& colors = UI::Colors();
        char sizeText[64] = {};
        if (total)
            std::snprintf(sizeText, sizeof(sizeText), "%lu / %lu KB",
                static_cast<unsigned long>(downloaded / 1024),
                static_cast<unsigned long>(total / 1024));
        else
            std::snprintf(sizeText, sizeof(sizeText), "%lu KB received",
                static_cast<unsigned long>(downloaded / 1024));

        UI::BeginFrame();
        C2D_TargetClear(UI::BottomTarget(), colors.background);
        C2D_SceneBegin(UI::BottomTarget());
        UI::DrawText("Store download", 18, 24, 0.72f, colors.ink);
        UI::DrawText("Receiving a file from the catalog", 18, 65, 0.34f, colors.muted);
        UI::FillRect(18, 112, 284, 14, colors.line);
        float fraction = 0.0f;
        if (total)
        {
            fraction = static_cast<float>(downloaded) / static_cast<float>(total);
            if (fraction > 1.0f) fraction = 1.0f;
        }
        else
            fraction = static_cast<float>((downloaded / 16384) % 8 + 1) / 10.0f;
        UI::FillRect(18, 112, 284.0f * fraction, 14, colors.accent);
        UI::DrawText(sizeText, 18, 145, 0.42f, colors.ink);
        char etaText[64] = {};
        if (total && etaSeconds < 86400)
            std::snprintf(etaText, sizeof(etaText), "Approx. %u:%02u remaining",
                etaSeconds / 60, etaSeconds % 60);
        else
            std::snprintf(etaText, sizeof(etaText), total ? "Estimating time remaining..." : "Waiting for server size...");
        UI::DrawText(etaText, 18, 172, 0.38f, colors.muted);
        UI::DrawText("Hold B to cancel", 18, 198, 0.38f, colors.accentDark);
        UI::EndFrame();
    }

    struct StoreFileSink
    {
        FILE* file;
        u32 downloaded;
        bool writeFailed;
        const char* outputPath;
        TransferProgressState progress;
        bool cancelled;
    };

    bool WriteStoreFile(void* opaque, const u8* data, std::size_t size)
    {
        StoreFileSink* sink = static_cast<StoreFileSink*>(opaque);
        if (!sink || !sink->file || std::fwrite(data, 1, size, sink->file) != size)
        {
            if (sink) sink->writeFailed = true;
            return false;
        }
        sink->downloaded += static_cast<u32>(size);
        return true;
    }

    bool StoreTransferProgress(void* opaque, unsigned long long downloaded, unsigned long long total)
    {
        StoreFileSink* sink = static_cast<StoreFileSink*>(opaque);
        if (!sink) return false;
        hidScanInput();
        if (hidKeysHeld() & KEY_B) { sink->cancelled = true; return false; }
        const u64 now = osGetTime();
        if (now - sink->progress.lastTime >= 500 || downloaded == total)
        {
            if (sink->progress.lastTime && now > sink->progress.lastTime && downloaded > sink->progress.lastBytes)
            {
                const double instant = static_cast<double>(downloaded - sink->progress.lastBytes) * 1000.0 /
                    static_cast<double>(now - sink->progress.lastTime);
                sink->progress.bytesPerSecond = sink->progress.bytesPerSecond > 0.0 ?
                    sink->progress.bytesPerSecond * 0.65 + instant * 0.35 : instant;
            }
            sink->progress.lastBytes = downloaded; sink->progress.lastTime = now;
            unsigned eta = 86400;
            if (total > downloaded && sink->progress.bytesPerSecond > 1.0)
                eta = static_cast<unsigned>((total - downloaded) / sink->progress.bytesPerSecond);
            DrawStoreTransferProgress(sink->outputPath, static_cast<u32>(downloaded),
                total > 0 ? static_cast<u32>(total) : 0, eta);
        }
        return true;
    }

    struct ScreenOffGuard { bool previous; ScreenOffGuard() : previous(aptIsSleepAllowed()) { aptSetSleepAllowed(false); } ~ScreenOffGuard() { aptSetSleepAllowed(previous); } };

    bool DownloadStoreFile(const char* url, const char* outputPath)
    {
        const unsigned long configuredLimit = Settings::Current().storeDownloadLimitMiB;
        const unsigned long maxStoreDownload = configuredLimit == 0 || configuredLimit >= 4096 ?
            0xFFFFFFFFUL : configuredLimit * 1024UL * 1024UL;
        char temporaryPath[224] = {};
        std::snprintf(temporaryPath, sizeof(temporaryPath), "%s.part", outputPath);
        FILE* file = std::fopen(temporaryPath, "wb");
        if (!file)
        {
            std::snprintf(storeMessage, sizeof(storeMessage), "Cannot create download file on SD");
            storeErrorPending = true;
            return false;
        }

        StoreFileSink sink = { file, 0, false, outputPath, {}, false };
        HttpClient::Diagnostics diagnostics = {};
        bool requestOk = false;
        {
            ScreenOffGuard screenOff;
            const bool previousHome = aptIsHomeAllowed();
            aptSetHomeAllowed(false);
            requestOk = HttpClient::Get(url, "3DSML Store",
                maxStoreDownload, WriteStoreFile, &sink, &diagnostics,
                StoreTransferProgress, &sink);
            aptSetHomeAllowed(previousHome);
        }
        if (std::fclose(file) != 0)
            sink.writeFailed = true;

        bool success = requestOk && !sink.writeFailed && sink.downloaded > 0;
        if (success)
        {
            std::remove(outputPath);
            success = std::rename(temporaryPath, outputPath) == 0;
        }
        if (!success)
            std::remove(temporaryPath);

        if (success)
            std::snprintf(storeMessage, sizeof(storeMessage), "Download complete");
        else if (sink.cancelled)
            std::snprintf(storeMessage, sizeof(storeMessage), "Download cancelled; partial file removed");
        else if (sink.writeFailed)
            std::snprintf(storeMessage, sizeof(storeMessage), "SD card write failed; partial file removed");
        else
            HttpClient::FormatError(storeMessage, sizeof(storeMessage),
                diagnostics, Settings::Current().extensiveErrors);
        if (!success)
            storeErrorPending = true;
        return success;
    }

    bool JsonStringAfter(const char* begin, const char* end, const char* key,
        char* output, unsigned outputSize)
    {
        if (!begin || !end || !key || !output || outputSize == 0)
            return false;
        output[0] = '\0';

        char pattern[48] = {};
        std::snprintf(pattern, sizeof(pattern), "\"%s\"", key);
        const char* keyStart = std::strstr(begin, pattern);
        if (!keyStart || keyStart >= end)
            return false;

        const char* colon = std::strchr(keyStart + std::strlen(pattern), ':');
        if (!colon || colon >= end)
            return false;

        const char* cursor = colon + 1;
        while (cursor < end && (*cursor == ' ' || *cursor == '\t' ||
            *cursor == '\r' || *cursor == '\n'))
            ++cursor;
        if (cursor >= end || *cursor != '"')
            return false;
        ++cursor;

        unsigned written = 0;
        while (cursor < end)
        {
            char value = *cursor++;
            if (value == '"')
            {
                output[written] = '\0';
                return written > 0;
            }

            if (value == '\\')
            {
                if (cursor >= end)
                    break;
                const char escaped = *cursor++;
                switch (escaped)
                {
                    case '"': value = '"'; break;
                    case '\\': value = '\\'; break;
                    case '/': value = '/'; break;
                    case 'b': value = '\b'; break;
                    case 'f': value = '\f'; break;
                    case 'n': value = ' '; break;
                    case 'r': value = ' '; break;
                    case 't': value = ' '; break;
                    case 'u':
                    {
                        // The catalogue UI is ASCII-oriented. Preserve basic
                        // ASCII Unicode escapes and replace other code points.
                        if (end - cursor < 4)
                        {
                            output[written] = '\0';
                            return false;
                        }
                        unsigned codepoint = 0;
                        bool valid = true;
                        for (int digit = 0; digit < 4; ++digit)
                        {
                            const char hex = cursor[digit];
                            unsigned nibble = 0;
                            if (hex >= '0' && hex <= '9') nibble = hex - '0';
                            else if (hex >= 'a' && hex <= 'f') nibble = hex - 'a' + 10;
                            else if (hex >= 'A' && hex <= 'F') nibble = hex - 'A' + 10;
                            else { valid = false; break; }
                            codepoint = (codepoint << 4) | nibble;
                        }
                        cursor += 4;
                        value = valid && codepoint >= 0x20 && codepoint <= 0x7E ?
                            static_cast<char>(codepoint) : '?';
                        break;
                    }
                    default:
                        value = escaped;
                        break;
                }
            }

            if (written + 1 >= outputSize)
            {
                output[written] = '\0';
                return false;
            }
            output[written++] = value;
        }

        output[written] = '\0';
        return false;
    }

    int JsonIntegerAfter(const char* begin, const char* end, const char* key, int fallback = 0)
    {
        if (!begin || !end || !key) return fallback;
        char pattern[48] = {};
        std::snprintf(pattern, sizeof(pattern), "\"%s\"", key);
        const char* keyStart = std::strstr(begin, pattern);
        if (!keyStart || keyStart >= end) return fallback;
        const char* colon = std::strchr(keyStart + std::strlen(pattern), ':');
        if (!colon || colon >= end) return fallback;
        const char* cursor = colon + 1;
        while (cursor < end && (*cursor == ' ' || *cursor == '\t' ||
            *cursor == '\r' || *cursor == '\n')) ++cursor;
        char* parsedEnd = nullptr;
        const long value = std::strtol(cursor, &parsedEnd, 10);
        if (parsedEnd == cursor || parsedEnd > end) return fallback;
        if (value < 0 || value > 64) return fallback;
        return static_cast<int>(value);
    }

    const char* JsonObjectEnd(const char* begin, const char* limit)
    {
        if (!begin || begin >= limit || *begin != '{')
            return nullptr;
        int depth = 0;
        bool inString = false;
        bool escaped = false;
        for (const char* cursor = begin; cursor < limit; ++cursor)
        {
            const char value = *cursor;
            if (inString)
            {
                if (escaped) escaped = false;
                else if (value == '\\') escaped = true;
                else if (value == '"') inString = false;
                continue;
            }
            if (value == '"') inString = true;
            else if (value == '{') ++depth;
            else if (value == '}' && --depth == 0) return cursor + 1;
        }
        return nullptr;
    }

    const char* JsonArrayEnd(const char* begin, const char* limit)
    {
        if (!begin || begin >= limit || *begin != '[')
            return nullptr;
        int depth = 0;
        bool inString = false;
        bool escaped = false;
        for (const char* cursor = begin; cursor < limit; ++cursor)
        {
            const char value = *cursor;
            if (inString)
            {
                if (escaped) escaped = false;
                else if (value == '\\') escaped = true;
                else if (value == '"') inString = false;
                continue;
            }
            if (value == '"') inString = true;
            else if (value == '[') ++depth;
            else if (value == ']' && --depth == 0) return cursor + 1;
        }
        return nullptr;
    }

    void LoadStoreCatalog()
    {
        storeEntryCount = 0;
        storeSelected = 0;
        storeScroll = 0;
        storeScanned = true;
        FILE* file = std::fopen(storePath, "rb");
        if (!file)
        {
            storeLoaded = false;
            std::snprintf(storeMessage, sizeof(storeMessage), "Download a catalog first");
            return;
        }
        if (std::fseek(file, 0, SEEK_END) != 0)
        {
            std::fclose(file); storeLoaded = false;
            std::snprintf(storeMessage, sizeof(storeMessage), "Cannot inspect catalog size");
            storeErrorPending = true; return;
        }
        const long catalogSize = std::ftell(file);
        if (catalogSize <= 0 || catalogSize > 2 * 1024 * 1024)
        {
            std::fclose(file); storeLoaded = false;
            std::snprintf(storeMessage, sizeof(storeMessage), "Catalog size is invalid or exceeds 2 MiB");
            storeErrorPending = true; return;
        }
        std::rewind(file);
        char* data = static_cast<char*>(std::malloc(static_cast<size_t>(catalogSize) + 1));
        if (!data)
        {
            std::fclose(file); storeLoaded = false;
            std::snprintf(storeMessage, sizeof(storeMessage), "Not enough memory for catalog");
            storeErrorPending = true; return;
        }
        const size_t length = std::fread(data, 1, static_cast<size_t>(catalogSize), file);
        std::fclose(file);
        data[length] = '\0';
        if (length != static_cast<size_t>(catalogSize))
        {
            std::free(data); storeLoaded = false;
            std::snprintf(storeMessage, sizeof(storeMessage), "Catalog read was incomplete");
            storeErrorPending = true; return;
        }
        const char* content = std::strstr(data, "\"storeContent\"");
        const char* root = content ? std::strpbrk(content, "[{") : nullptr;
        if (!root)
        {
            std::free(data); storeLoaded = false;
            std::snprintf(storeMessage, sizeof(storeMessage), "Catalog has no storeContent object");
            storeErrorPending = true; return;
        }
        const char* end = data + length;

        auto parseEntry = [&](const char* appBegin, const char* appEnd)
        {
            if (storeEntryCount >= MAX_STORE_ENTRIES)
                return;
            StoreEntry entry = {};
            const char* info = std::strstr(appBegin, "\"info\"");
            const char* infoObject = info && info < appEnd ? std::strchr(info, '{') : nullptr;
            const char* infoEnd = infoObject ? JsonObjectEnd(infoObject, appEnd) : nullptr;
            if (infoEnd)
            {
                JsonStringAfter(infoObject, infoEnd, "title", entry.title, sizeof(entry.title));
                JsonStringAfter(infoObject, infoEnd, "author", entry.author, sizeof(entry.author));
                JsonStringAfter(infoObject, infoEnd, "version", entry.version, sizeof(entry.version));
            }

            const char* optionCursor = appBegin + 1;
            while (optionCursor < appEnd && entry.optionCount < MAX_STORE_OPTIONS)
            {
                while (optionCursor < appEnd && (*optionCursor == ' ' ||
                    *optionCursor == '\t' || *optionCursor == '\r' ||
                    *optionCursor == '\n' || *optionCursor == ',')) ++optionCursor;
                if (optionCursor >= appEnd || *optionCursor == '}') break;
                if (*optionCursor != '"') { ++optionCursor; continue; }

                char optionName[96] = {};
                ++optionCursor;
                unsigned nameLength = 0;
                while (optionCursor < appEnd && *optionCursor != '"')
                {
                    char value = *optionCursor++;
                    if (value == '\\' && optionCursor < appEnd) value = *optionCursor++;
                    if (nameLength + 1 < sizeof(optionName))
                        optionName[nameLength++] = value;
                }
                if (optionCursor >= appEnd) break;
                ++optionCursor;
                while (optionCursor < appEnd && (*optionCursor == ' ' ||
                    *optionCursor == '\t' || *optionCursor == '\r' ||
                    *optionCursor == '\n')) ++optionCursor;
                if (optionCursor >= appEnd || *optionCursor != ':') break;
                ++optionCursor;
                while (optionCursor < appEnd && (*optionCursor == ' ' ||
                    *optionCursor == '\t' || *optionCursor == '\r' ||
                    *optionCursor == '\n')) ++optionCursor;

                if (optionCursor < appEnd && *optionCursor == '[' &&
                    std::strcmp(optionName, "info") != 0)
                {
                    const char* scriptEnd = JsonArrayEnd(optionCursor, appEnd);
                    if (!scriptEnd) break;
                    StoreOption& option = entry.options[entry.optionCount++];
                    std::snprintf(option.label, sizeof(option.label), "%.55s", optionName);
                    option.scriptOffset = static_cast<u32>(optionCursor - data);
                    option.scriptLength = static_cast<u32>(scriptEnd - optionCursor);
                    option.supported = option.scriptLength > 2;
                    JsonStringAfter(optionCursor, scriptEnd, "size", option.size, sizeof(option.size));

                    const char* step = optionCursor + 1;
                    while (step < scriptEnd)
                    {
                        while (step < scriptEnd && (*step == ' ' || *step == '\t' ||
                            *step == '\r' || *step == '\n' || *step == ',')) ++step;
                        if (step >= scriptEnd || *step == ']') break;
                        if (*step != '{') { ++step; continue; }
                        const char* stepEnd = JsonObjectEnd(step, scriptEnd);
                        if (!stepEnd) break;
                        char type[32] = {}, candidate[384] = {};
                        JsonStringAfter(step, stepEnd, "type", type, sizeof(type));
                        JsonStringAfter(step, stepEnd, "file", candidate, sizeof(candidate));
                        if (std::strcmp(type, "downloadFile") == 0 &&
                            std::strncmp(candidate, "https://", 8) == 0 && !option.fileUrl[0])
                            std::snprintf(option.fileUrl, sizeof(option.fileUrl), "%s", candidate);
                        step = stepEnd;
                    }
                    optionCursor = scriptEnd;
                }
                else if (optionCursor < appEnd && *optionCursor == '{')
                {
                    const char* nestedEnd = JsonObjectEnd(optionCursor, appEnd);
                    if (!nestedEnd) break;
                    if (std::strcmp(optionName, "info") != 0)
                    {
                        const char* scriptKey = std::strstr(optionCursor, "\"script\"");
                        const char* scriptArray = scriptKey && scriptKey < nestedEnd ?
                            std::strchr(scriptKey, '[') : nullptr;
                        const char* scriptEnd = scriptArray && scriptArray < nestedEnd ?
                            JsonArrayEnd(scriptArray, nestedEnd) : nullptr;
                        if (scriptEnd && entry.optionCount < MAX_STORE_OPTIONS)
                        {
                            StoreOption& option = entry.options[entry.optionCount++];
                            std::snprintf(option.label, sizeof(option.label), "%.55s", optionName);
                            option.scriptOffset = static_cast<u32>(scriptArray - data);
                            option.scriptLength = static_cast<u32>(scriptEnd - scriptArray);
                            option.supported = option.scriptLength > 2;
                            JsonStringAfter(optionCursor, nestedEnd, "size",
                                option.size, sizeof(option.size));
                            const char* step = scriptArray + 1;
                            while (step < scriptEnd)
                            {
                                while (step < scriptEnd && (*step == ' ' || *step == '\t' ||
                                    *step == '\r' || *step == '\n' || *step == ',')) ++step;
                                if (step >= scriptEnd || *step == ']') break;
                                if (*step != '{') { ++step; continue; }
                                const char* stepEnd = JsonObjectEnd(step, scriptEnd);
                                if (!stepEnd) break;
                                char type[32] = {}, candidate[384] = {};
                                JsonStringAfter(step, stepEnd, "type", type, sizeof(type));
                                JsonStringAfter(step, stepEnd, "file", candidate, sizeof(candidate));
                                if (std::strcmp(type, "downloadFile") == 0 &&
                                    std::strncmp(candidate, "https://", 8) == 0 &&
                                    !option.fileUrl[0])
                                    std::snprintf(option.fileUrl, sizeof(option.fileUrl),
                                        "%s", candidate);
                                step = stepEnd;
                            }
                        }
                    }
                    optionCursor = nestedEnd;
                }
                else if (optionCursor < appEnd && *optionCursor == '[')
                {
                    const char* nestedEnd = JsonArrayEnd(optionCursor, appEnd);
                    if (!nestedEnd) break;
                    optionCursor = nestedEnd;
                }
                else
                {
                    while (optionCursor < appEnd && *optionCursor != ',' &&
                        *optionCursor != '}') ++optionCursor;
                }
            }
            if (entry.title[0] && entry.optionCount > 0)
                storeEntries[storeEntryCount++] = entry;
        };

        if (*root == '[')
        {
            const char* cursor = root + 1;
            while (cursor < end && storeEntryCount < MAX_STORE_ENTRIES)
            {
                while (cursor < end && (*cursor == ' ' || *cursor == '\t' ||
                    *cursor == '\r' || *cursor == '\n' || *cursor == ',')) ++cursor;
                if (cursor >= end || *cursor == ']') break;
                if (*cursor != '{') { ++cursor; continue; }
                const char* appEnd = JsonObjectEnd(cursor, end);
                if (!appEnd) break;
                parseEntry(cursor, appEnd);
                cursor = appEnd;
            }
        }
        else
        {
            const char* cursor = root + 1;
            while (cursor < end && storeEntryCount < MAX_STORE_ENTRIES)
            {
                while (cursor < end && (*cursor == ' ' || *cursor == '\t' ||
                    *cursor == '\r' || *cursor == '\n' || *cursor == ',')) ++cursor;
                if (cursor >= end || *cursor == '}') break;
                if (*cursor != '"') { ++cursor; continue; }
                while (cursor < end && *cursor != '"') ++cursor;
                if (cursor >= end) break;
                ++cursor;
                while (cursor < end && (*cursor == ' ' || *cursor == '\t' ||
                    *cursor == '\r' || *cursor == '\n')) ++cursor;
                if (cursor >= end || *cursor != ':') break;
                ++cursor;
                while (cursor < end && (*cursor == ' ' || *cursor == '\t' ||
                    *cursor == '\r' || *cursor == '\n')) ++cursor;
                if (cursor >= end || *cursor != '{') { ++cursor; continue; }
                const char* appEnd = JsonObjectEnd(cursor, end);
                if (!appEnd) break;
                parseEntry(cursor, appEnd);
                cursor = appEnd;
            }
        }
        std::free(data);
        storeLoaded = storeEntryCount > 0;
        std::snprintf(storeMessage, sizeof(storeMessage), storeLoaded ?
            "%d catalog entries" : "No catalog entries found", storeEntryCount);
        if (!storeLoaded) storeErrorPending = true;
    }

    bool NormalizeStorePath(const char* input, char* output, unsigned capacity)
    {
        if (!input || !input[0] || !output || capacity < 8)
            return false;
        output[0] = '\0';
        const char* relative = input;
        if (std::strncmp(input, "%3DSX%/", 7) == 0)
        {
            std::snprintf(output, capacity, "sdmc:/3ds/%s", input + 7);
            relative = nullptr;
        }
        else if (std::strncmp(input, "%NDS%/", 6) == 0)
        {
            std::snprintf(output, capacity, "sdmc:/_nds/%s", input + 6);
            relative = nullptr;
        }
        else if (std::strncmp(input, "%CIA%/", 6) == 0)
        {
            std::snprintf(output, capacity, "sdmc:/%s", input + 6);
            relative = nullptr;
        }
        else if (std::strncmp(input, "sdmc:/", 6) == 0)
        {
            std::snprintf(output, capacity, "%s", input);
            relative = nullptr;
        }
        else if (input[0] == '/')
        {
            std::snprintf(output, capacity, "sdmc:%s", input);
            relative = nullptr;
        }
        else
            std::snprintf(output, capacity, "sdmc:/%s", input);

        if (relative && std::strlen(input) + 7 >= capacity)
            return false;
        if (!output[0] || std::strlen(output) >= capacity - 1)
            return false;
        const char* segment = output + 6;
        while (*segment)
        {
            const char* end = std::strchr(segment, '/');
            const size_t length = end ? static_cast<size_t>(end - segment) : std::strlen(segment);
            if (length == 2 && segment[0] == '.' && segment[1] == '.')
                return false;
            if (!end) break;
            segment = end + 1;
        }
        return true;
    }

    bool EnsureStoreParentDirectories(const char* path)
    {
        if (!path || std::strncmp(path, "sdmc:/", 6) != 0)
            return false;
        char parent[256] = {};
        std::snprintf(parent, sizeof(parent), "%s", path);
        for (char* cursor = parent + 6; *cursor; ++cursor)
        {
            if (*cursor == '/')
            {
                *cursor = '\0';
                if (parent[6] && mkdir(parent, 0777) != 0 && errno != EEXIST)
                    return false;
                *cursor = '/';
            }
        }
        return true;
    }

    bool CopyStoreFile(const char* source, const char* destination)
    {
        FILE* input = std::fopen(source, "rb");
        if (!input)
            return false;
        if (!EnsureStoreParentDirectories(destination))
        {
            std::fclose(input);
            return false;
        }
        FILE* output = std::fopen(destination, "wb");
        if (!output)
        {
            std::fclose(input);
            return false;
        }
        u8 buffer[16 * 1024] = {};
        bool success = true;
        while (true)
        {
            const size_t count = std::fread(buffer, 1, sizeof(buffer), input);
            if (count && std::fwrite(buffer, 1, count, output) != count)
            {
                success = false;
                break;
            }
            if (count < sizeof(buffer))
            {
                if (std::ferror(input)) success = false;
                break;
            }
        }
        if (std::fclose(input) != 0) success = false;
        if (std::fclose(output) != 0) success = false;
        if (!success) std::remove(destination);
        return success;
    }

    bool StoreGlobMatch(const char* pattern, const char* value)
    {
        if (!pattern || !value) return false;
        while (*pattern)
        {
            if (*pattern == '*')
            {
                ++pattern;
                if (!*pattern) return true;
                while (*value)
                {
                    if (StoreGlobMatch(pattern, value)) return true;
                    ++value;
                }
                return false;
            }
            if (*pattern == '?' || *pattern == *value)
            {
                if (!*value) return false;
                ++pattern;
                ++value;
            }
            else return false;
        }
        return *value == '\0';
    }

    bool ResolveStoreReleaseAsset(const char* repository, const char* filePattern,
        char* outputUrl, unsigned outputSize)
    {
        if (!repository || !filePattern || !outputUrl || outputSize == 0)
            return false;
        char repo[128] = {};
        const char* source = repository;
        if (std::strncmp(source, "https://github.com/", 19) == 0)
            source += 19;
        std::snprintf(repo, sizeof(repo), "%s", source);
        char* query = std::strpbrk(repo, "?#");
        if (query) *query = '\0';
        char* ownerSlash = std::strchr(repo, '/');
        if (ownerSlash)
        {
            char* extraSlash = std::strchr(ownerSlash + 1, '/');
            if (extraSlash) *extraSlash = '\0';
        }
        if (!repo[0] || !std::strchr(repo, '/'))
            return false;

        char apiUrl[256] = {};
        std::snprintf(apiUrl, sizeof(apiUrl),
            "https://api.github.com/repos/%.120s/releases/latest", repo);
        const char* metadataPath = "sdmc:/3ds/3DSML/downloads/release-metadata.json";
        if (!DownloadStoreFile(apiUrl, metadataPath))
            return false;

        FILE* file = std::fopen(metadataPath, "rb");
        if (!file)
        {
            std::remove(metadataPath);
            return false;
        }
        std::fseek(file, 0, SEEK_END);
        const long size = std::ftell(file);
        std::rewind(file);
        if (size <= 0 || size > 1024 * 1024)
        {
            std::fclose(file);
            std::remove(metadataPath);
            return false;
        }
        char* json = static_cast<char*>(std::malloc(static_cast<size_t>(size) + 1));
        if (!json)
        {
            std::fclose(file);
            std::remove(metadataPath);
            return false;
        }
        const size_t read = std::fread(json, 1, static_cast<size_t>(size), file);
        std::fclose(file);
        std::remove(metadataPath);
        json[read] = '\0';
        bool found = false;
        const char* assets = std::strstr(json, "\"assets\"");
        const char* array = assets ? std::strchr(assets, '[') : nullptr;
        const char* end = array ? JsonArrayEnd(array, json + read) : nullptr;
        if (array && end)
        {
            const char* cursor = array + 1;
            while (cursor < end)
            {
                while (cursor < end && (*cursor == ' ' || *cursor == '\t' ||
                    *cursor == '\r' || *cursor == '\n' || *cursor == ',')) ++cursor;
                if (cursor >= end || *cursor == ']') break;
                if (*cursor != '{') { ++cursor; continue; }
                const char* assetEnd = JsonObjectEnd(cursor, end);
                if (!assetEnd) break;
                char name[192] = {}, url[384] = {};
                JsonStringAfter(cursor, assetEnd, "name", name, sizeof(name));
                JsonStringAfter(cursor, assetEnd, "browser_download_url", url, sizeof(url));
                if (name[0] && url[0] && StoreGlobMatch(filePattern, name))
                {
                    std::snprintf(outputUrl, outputSize, "%s", url);
                    found = true;
                    break;
                }
                cursor = assetEnd;
            }
        }
        std::free(json);
        if (!found)
            std::snprintf(storeMessage, sizeof(storeMessage),
                "No release asset matched: %.80s", filePattern);
        return found;
    }

    bool ExtractStoreArchive(const char* archivePath, const char* memberPattern,
        const char* outputPath)
    {
        if (!archivePath || !memberPattern || !outputPath)
            return false;
        const bool prefixMode = memberPattern[0] == '^';
        const char* prefix = prefixMode ? memberPattern + 1 : memberPattern;
        const size_t prefixLength = std::strlen(prefix);
        struct archive* reader = archive_read_new();
        if (!reader)
            return false;
        archive_read_support_filter_all(reader);
        archive_read_support_format_all(reader);
        if (archive_read_open_filename(reader, archivePath, 16 * 1024) != ARCHIVE_OK)
        {
            archive_read_free(reader);
            return false;
        }
        bool extracted = false;
        struct archive_entry* entry = nullptr;
        while (archive_read_next_header(reader, &entry) == ARCHIVE_OK)
        {
            const char* member = archive_entry_pathname(entry);
            if (!member)
            {
                archive_read_data_skip(reader);
                continue;
            }
            const char* relative = nullptr;
            if (prefixMode)
            {
                bool matches = true;
                for (size_t i = 0; i < prefixLength; ++i)
                {
                    if (!member[i] || (prefix[i] != '.' && prefix[i] != member[i]))
                    {
                        matches = false;
                        break;
                    }
                }
                if (!matches || (member[prefixLength] &&
                    member[prefixLength] != '/' && prefix[prefixLength - 1] != '/'))
                {
                    archive_read_data_skip(reader);
                    continue;
                }
                relative = member + prefixLength;
                while (*relative == '/') ++relative;
            }
            else
            {
                if (!StoreGlobMatch(memberPattern, member))
                {
                    archive_read_data_skip(reader);
                    continue;
                }
            }

            char destination[384] = {};
            if (prefixMode)
            {
                std::snprintf(destination, sizeof(destination), "%s", outputPath);
                if (relative && *relative)
                {
                    const size_t current = std::strlen(destination);
                    if (current + std::strlen(relative) + 2 >= sizeof(destination))
                    {
                        archive_read_data_skip(reader);
                        continue;
                    }
                    if (current && destination[current - 1] != '/')
                        std::strcat(destination, "/");
                    std::strcat(destination, relative);
                }
            }
            else
                std::snprintf(destination, sizeof(destination), "%s", outputPath);

            char normalized[384] = {};
            if (!NormalizeStorePath(destination, normalized, sizeof(normalized)))
            {
                archive_read_data_skip(reader);
                continue;
            }
            if (archive_entry_filetype(entry) == AE_IFDIR)
            {
                EnsureStoreParentDirectories(normalized);
                if (mkdir(normalized, 0777) == 0 || errno == EEXIST)
                    extracted = true;
                archive_read_data_skip(reader);
                continue;
            }
            if (archive_entry_filetype(entry) != AE_IFREG)
            {
                archive_read_data_skip(reader);
                continue;
            }
            if (!EnsureStoreParentDirectories(normalized))
            {
                archive_read_data_skip(reader);
                continue;
            }
            FILE* output = std::fopen(normalized, "wb");
            if (!output)
            {
                archive_read_data_skip(reader);
                continue;
            }
            u8 buffer[16 * 1024] = {};
            bool fileSuccess = true;
            while (true)
            {
                const la_ssize_t count = archive_read_data(reader, buffer, sizeof(buffer));
                if (count == 0) break;
                if (count < 0 || std::fwrite(buffer, 1, static_cast<size_t>(count), output) !=
                    static_cast<size_t>(count))
                {
                    fileSuccess = false;
                    break;
                }
            }
            if (std::fclose(output) != 0) fileSuccess = false;
            if (fileSuccess)
                extracted = true;
            else
                std::remove(normalized);
            if (!prefixMode)
                break;
        }
        archive_read_close(reader);
        archive_read_free(reader);
        return extracted;
    }

    bool AskStorePrompt(const char* title, const char* message)
    {
        bool answered = false;
        bool accepted = false;
        while (aptMainLoop() && !answered)
        {
            hidScanInput();
            const u32 pressed = hidKeysDown();
            if (pressed & KEY_A) { accepted = true; answered = true; }
            else if (pressed & (KEY_B | KEY_START)) { accepted = false; answered = true; }

            const UI::Palette& colors = UI::Colors();
            UI::PrepareThemeBackground();
            UI::BeginFrame();
            C2D_TargetClear(UI::TopTarget(), colors.background);
            C2D_TargetClear(UI::TopRightTarget(), colors.background);
            C2D_SceneBegin(UI::TopTarget());
            UI::SetStereoOffset(0.0f);
            UI::DrawThemeBackground(true);
            UI::DrawStatusBar();
            UI::DrawCenteredText(title ? title : "Store", 200, 76, 0.78f, colors.ink);
            UI::DrawCenteredText("Install option", 200, 112, 0.42f, colors.muted);
            C2D_SceneBegin(UI::TopRightTarget());
            UI::SetStereoOffset(0.0f);
            UI::DrawThemeBackground(true);
            UI::DrawStatusBar();
            UI::DrawCenteredText(title ? title : "Store", 200, 76, 0.78f, colors.ink);
            C2D_TargetClear(UI::BottomTarget(), colors.background);
            C2D_SceneBegin(UI::BottomTarget());
            UI::SetStereoOffset(0.0f);
            UI::DrawThemeBackground(false);
            UI::FillRect(8, 35, 304, 164, colors.line);
            UI::FillRect(10, 37, 300, 160, colors.panel);
            UI::DrawText(message ? message : "Continue?", 20, 55, 0.42f, colors.ink);
            UI::DrawText("A Yes", 28, 173, 0.44f, colors.accentDark);
            UI::DrawText("B No / skip", 180, 173, 0.44f, colors.accentDark);
            UI::EndFrame();
            gspWaitForVBlank();
        }
        return answered && accepted;
    }

    bool ExecuteStoreOption(const StoreEntry& entry, const StoreOption& option)
    {
        if (!option.scriptLength || option.scriptLength > 64 * 1024)
        {
            std::snprintf(storeMessage, sizeof(storeMessage), "Catalog option has no usable script");
            return false;
        }
        FILE* catalog = std::fopen(storePath, "rb");
        if (!catalog)
        {
            std::snprintf(storeMessage, sizeof(storeMessage), "Cannot reopen the selected catalog");
            return false;
        }
        if (std::fseek(catalog, static_cast<long>(option.scriptOffset), SEEK_SET) != 0)
        {
            std::fclose(catalog);
            std::snprintf(storeMessage, sizeof(storeMessage), "Cannot seek to the selected script");
            return false;
        }
        char* script = static_cast<char*>(std::malloc(static_cast<size_t>(option.scriptLength) + 1));
        if (!script)
        {
            std::fclose(catalog);
            std::snprintf(storeMessage, sizeof(storeMessage), "Not enough memory for install script");
            return false;
        }
        const size_t bytes = std::fread(script, 1, option.scriptLength, catalog);
        std::fclose(catalog);
        script[bytes] = '\0';
        if (bytes != option.scriptLength)
        {
            std::free(script);
            std::snprintf(storeMessage, sizeof(storeMessage), "Could not read the complete install script");
            return false;
        }

        bool success = true;
        bool installed = false;
        bool downloaded = false;
        bool stopRequested = false;
        int skipSteps = 0;
        const char* cursor = script + 1;
        const char* scriptEnd = script + bytes;
        unsigned stepNumber = 0;
        while (cursor < scriptEnd && success)
        {
            while (cursor < scriptEnd && (*cursor == ' ' || *cursor == '\t' ||
                *cursor == '\r' || *cursor == '\n' || *cursor == ',')) ++cursor;
            if (cursor >= scriptEnd || *cursor == ']') break;
            if (*cursor != '{') { ++cursor; continue; }
            const char* stepEnd = JsonObjectEnd(cursor, scriptEnd);
            if (!stepEnd) { success = false; break; }
            char type[32] = {}, file[384] = {}, output[384] = {};
            char input[192] = {}, directory[384] = {}, repo[128] = {};
            char message[128] = {};
            JsonStringAfter(cursor, stepEnd, "type", type, sizeof(type));
            JsonStringAfter(cursor, stepEnd, "file", file, sizeof(file));
            JsonStringAfter(cursor, stepEnd, "output", output, sizeof(output));
            JsonStringAfter(cursor, stepEnd, "input", input, sizeof(input));
            JsonStringAfter(cursor, stepEnd, "directory", directory, sizeof(directory));
            JsonStringAfter(cursor, stepEnd, "repo", repo, sizeof(repo));
            JsonStringAfter(cursor, stepEnd, "message", message, sizeof(message));
            ++stepNumber;
            if (skipSteps > 0)
            {
                --skipSteps;
                cursor = stepEnd;
                continue;
            }
            if (message[0])
                std::snprintf(storeMessage, sizeof(storeMessage), "%.120s", message);

            char sourcePath[384] = {}, destinationPath[384] = {};
            if (std::strcmp(type, "downloadFile") == 0 ||
                std::strcmp(type, "downloadRelease") == 0)
            {
                char url[512] = {};
                if (std::strcmp(type, "downloadFile") == 0)
                    std::snprintf(url, sizeof(url), "%s", file);
                else if (!ResolveStoreReleaseAsset(repo, file, url, sizeof(url)))
                    success = false;

                if (success && std::strncmp(url, "https://", 8) != 0)
                    success = false;
                if (success)
                {
                    if (output[0])
                        success = NormalizeStorePath(output, destinationPath, sizeof(destinationPath));
                    else
                    {
                        const char* slash = std::strrchr(url, '/');
                        const char* filename = slash ? slash + 1 : "download.bin";
                        const char* query = std::strpbrk(filename, "?#");
                        const size_t length = query ? static_cast<size_t>(query - filename) :
                            std::strlen(filename);
                        if (!length || length > 100)
                            success = false;
                        else
                        {
                            char safeName[112] = {};
                            std::memcpy(safeName, filename, length);
                            std::snprintf(destinationPath, sizeof(destinationPath),
                                "sdmc:/3ds/3DSML/downloads/%.110s", safeName);
                        }
                    }
                }
                if (success)
                {
                    EnsureStoreParentDirectories(destinationPath);
                    success = DownloadStoreFile(url, destinationPath);
                    downloaded = success;
                    if (success)
                        std::snprintf(storeDownloadedPath, sizeof(storeDownloadedPath),
                            "%s", destinationPath);
                }
            }
            else if (std::strcmp(type, "installCia") == 0)
            {
                success = NormalizeStorePath(file, sourcePath, sizeof(sourcePath)) &&
                    InstallCia(sourcePath);
                installed = success;
            }
            else if (std::strcmp(type, "deleteFile") == 0)
            {
                success = NormalizeStorePath(file, sourcePath, sizeof(sourcePath)) &&
                    (std::remove(sourcePath) == 0 || errno == ENOENT);
            }
            else if (std::strcmp(type, "extractFile") == 0)
            {
                success = NormalizeStorePath(file, sourcePath, sizeof(sourcePath)) &&
                    NormalizeStorePath(output, destinationPath, sizeof(destinationPath)) &&
                    input[0] && ExtractStoreArchive(sourcePath, input, destinationPath);
            }
            else if (std::strcmp(type, "mkdir") == 0)
            {
                success = NormalizeStorePath(directory, destinationPath, sizeof(destinationPath)) &&
                    EnsureStoreParentDirectories(destinationPath) &&
                    (mkdir(destinationPath, 0777) == 0 || errno == EEXIST);
            }
            else if (std::strcmp(type, "copy") == 0)
            {
                success = NormalizeStorePath(file, sourcePath, sizeof(sourcePath)) &&
                    NormalizeStorePath(output, destinationPath, sizeof(destinationPath)) &&
                    CopyStoreFile(sourcePath, destinationPath);
            }
            else if (std::strcmp(type, "move") == 0)
            {
                success = NormalizeStorePath(file, sourcePath, sizeof(sourcePath)) &&
                    NormalizeStorePath(output, destinationPath, sizeof(destinationPath)) &&
                    EnsureStoreParentDirectories(destinationPath) &&
                    (std::remove(destinationPath) == 0 || errno == ENOENT) &&
                    std::rename(sourcePath, destinationPath) == 0;
            }
            else if (std::strcmp(type, "rmdir") == 0)
            {
                success = NormalizeStorePath(directory, destinationPath, sizeof(destinationPath)) &&
                    (rmdir(destinationPath) == 0 || errno == ENOENT);
            }
            else if (std::strcmp(type, "promptMessage") == 0)
            {
                const int count = JsonIntegerAfter(cursor, stepEnd, "count", 0);
                if (!AskStorePrompt(entry.title, message))
                    skipSteps = count;
            }
            else if (std::strcmp(type, "exit") == 0)
            {
                stopRequested = true;
            }
            else
            {
                std::snprintf(storeMessage, sizeof(storeMessage),
                    "Unsupported UniStore step: %.60s", type);
                success = false;
            }
            if (!success && !storeErrorPending)
                std::snprintf(storeMessage, sizeof(storeMessage),
                    "UniStore step %u failed: %.48s", stepNumber, type);
            if (stopRequested)
                break;
            cursor = stepEnd;
        }
        std::free(script);
        if (success)
        {
            if (installed)
                std::snprintf(storeMessage, sizeof(storeMessage), "Installed %.48s", entry.title);
            else if (downloaded)
                std::snprintf(storeMessage, sizeof(storeMessage), "Downloaded %.48s", entry.title);
            else
                std::snprintf(storeMessage, sizeof(storeMessage), "Completed %.48s", entry.title);
        }
        return success;
    }

    void DownloadSelectedStoreEntry()
    {
        if (!storeLoaded || storeSelected < 0 || storeSelected >= storeEntryCount)
        {
            std::snprintf(storeMessage, sizeof(storeMessage), "Select a catalog entry first");
            storeErrorPending = true;
            return;
        }
        const StoreEntry& entry = storeEntries[storeSelected];
        if (storeOptionSelected < 0 || storeOptionSelected >= entry.optionCount)
        {
            std::snprintf(storeMessage, sizeof(storeMessage), "Select a download option");
            storeErrorPending = true;
            return;
        }
        const StoreOption& option = entry.options[storeOptionSelected];
        if (!option.supported || !option.scriptLength)
        {
            std::snprintf(storeMessage, sizeof(storeMessage), "This catalog option has no install script");
            storeErrorPending = true;
            return;
        }
        mkdir("sdmc:/3ds", 0777);
        mkdir("sdmc:/3ds/3DSML", 0777);
        mkdir("sdmc:/3ds/3DSML/downloads", 0777);
        storeErrorPending = false;
        storeInstallPrompt = false;
        std::snprintf(storeMessage, sizeof(storeMessage), "Preparing %.48s", entry.title);
        if (!ExecuteStoreOption(entry, option))
        {
            storeErrorPending = true;
            return;
        }
        storeErrorPending = false;
    }

    bool InstallStoreDownload()
    {
        if (!storeDownloadedPath[0])
        {
            std::snprintf(storeMessage, sizeof(storeMessage), "No completed Store download to install");
            return false;
        }
        if (storeDownloadedFormat == 1)
        {
            if (!InstallCia(storeDownloadedPath))
            {
                std::snprintf(storeMessage, sizeof(storeMessage), "CIA downloaded; installation failed");
                return false;
            }
            std::snprintf(storeMessage, sizeof(storeMessage), "CIA installed successfully");
            return true;
        }

        char folderName[48] = {};
        unsigned written = 0;
        for (const char* p = storeDownloadedTitle; *p && written < sizeof(folderName) - 1; ++p)
        {
            const char c = *p;
            if ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
                (c >= '0' && c <= '9') || c == '-' || c == '_')
                folderName[written++] = c;
            else if (c == ' ' && written && folderName[written - 1] != '-')
                folderName[written++] = '-';
        }
        while (written && folderName[written - 1] == '-') folderName[--written] = '\0';
        if (!written) std::snprintf(folderName, sizeof(folderName), "3DSML-Homebrew");
        mkdir("sdmc:/3ds", 0777);
        char destinationDirectory[128] = {};
        std::snprintf(destinationDirectory, sizeof(destinationDirectory), "sdmc:/3ds/%.47s", folderName);
        if (mkdir(destinationDirectory, 0777) != 0 && errno != EEXIST)
        {
            std::snprintf(storeMessage, sizeof(storeMessage), "Could not create Homebrew folder");
            return false;
        }
        const char* filename = std::strrchr(storeDownloadedPath, '/');
        filename = filename ? filename + 1 : "app.3dsx";
        char destination[224] = {};
        BuildChildPath(destination, sizeof(destination), destinationDirectory, filename);
        if (std::strcmp(destination, storeDownloadedPath) != 0)
        {
            struct stat existing = {};
            if (stat(destination, &existing) == 0)
            {
                std::snprintf(storeMessage, sizeof(storeMessage), "Destination already exists");
                return false;
            }
            if (std::rename(storeDownloadedPath, destination) != 0)
            {
                std::snprintf(storeMessage, sizeof(storeMessage), "Could not place 3DSX in /3ds");
                return false;
            }
        }
        std::snprintf(storeDownloadedPath, sizeof(storeDownloadedPath), "%s", destination);
        std::snprintf(storeMessage, sizeof(storeMessage), "3DSX placed in /3ds; open Homebrew Launcher");
        return true;
    }

    bool QueueSelectedStoreEntry()
    {
        if (!storeLoaded || storeSelected < 0 || storeSelected >= storeEntryCount) return false;
        if (storeQueueCount >= MAX_STORE_QUEUE) { std::snprintf(storeMessage, sizeof(storeMessage), "Download queue is full"); return false; }
        if (storeOptionSelected < 0 ||
            storeOptionSelected >= storeEntries[storeSelected].optionCount ||
            !storeEntries[storeSelected].options[storeOptionSelected].supported)
        {
            std::snprintf(storeMessage, sizeof(storeMessage), "This catalog option needs a script installer");
            return false;
        }
        const int packedOption = storeSelected * MAX_STORE_OPTIONS + storeOptionSelected;
        for (int i=0;i<storeQueueCount;++i) if (storeQueue[i] == packedOption) { std::snprintf(storeMessage, sizeof(storeMessage), "Already in download queue"); return false; }
        storeQueue[storeQueueCount++] = packedOption;
        std::snprintf(storeMessage, sizeof(storeMessage), "Queued %s (%d)", storeEntries[storeSelected].title, storeQueueCount);
        return true;
    }

    void ProcessStoreQueue()
    {
        if (storeQueueCount <= 0) { std::snprintf(storeMessage, sizeof(storeMessage), "Download queue is empty"); return; }
        storeSelected = storeQueue[0] / MAX_STORE_OPTIONS;
        storeOptionSelected = storeQueue[0] % MAX_STORE_OPTIONS;
        DownloadSelectedStoreEntry();
        if (!storeErrorPending)
        {
            for (int i=1;i<storeQueueCount;++i) storeQueue[i-1]=storeQueue[i];
            --storeQueueCount;
        }
    }

    void ProcessAllStoreQueue()
    {
        if (storeQueueCount <= 0)
        {
            std::snprintf(storeMessage, sizeof(storeMessage), "Download queue is empty");
            return;
        }

        const int requested = storeQueueCount;
        int completed = 0;
        while (storeQueueCount > 0 && aptMainLoop())
        {
            const int packed = storeQueue[0];
            const int appIndex = packed / MAX_STORE_OPTIONS;
            const int optionIndex = packed % MAX_STORE_OPTIONS;
            if (appIndex < 0 || appIndex >= storeEntryCount ||
                optionIndex < 0 || optionIndex >= storeEntries[appIndex].optionCount)
            {
                storeErrorPending = true;
                std::snprintf(storeMessage, sizeof(storeMessage), "Queue item is no longer valid");
                break;
            }

            storeSelected = appIndex;
            storeOptionSelected = optionIndex;
            char progress[96] = {};
            std::snprintf(progress, sizeof(progress), "Item %d of %d: %.54s",
                completed + 1, requested, storeEntries[appIndex].title);
            UI::DrawLoadingScreen("Store queue", progress);
            storeErrorPending = false;
            DownloadSelectedStoreEntry();
            if (storeErrorPending)
                break;

            for (int i = 1; i < storeQueueCount; ++i)
                storeQueue[i - 1] = storeQueue[i];
            --storeQueueCount;
            ++completed;
        }

        storeQueueSelection = storeQueueCount > 0 ?
            std::min(storeQueueSelection, storeQueueCount - 1) : 0;
        if (storeErrorPending)
        {
            char failure[64] = {};
            std::snprintf(failure, sizeof(failure), "%.63s", storeMessage);
            std::snprintf(storeMessage, sizeof(storeMessage),
                "%d/%d completed; stopped: %.36s", completed, requested, failure);
        }
        else
            std::snprintf(storeMessage, sizeof(storeMessage),
                "Install All finished: %d item(s)", completed);
    }

    void DownloadDefaultStore()
    {
        mkdir("sdmc:/3ds", 0777);
        mkdir("sdmc:/3ds/3DSML", 0777);
        mkdir("sdmc:/3ds/3DSML/store", 0777);
        if (DownloadStoreFile(DEFAULT_UNISTORE_URL,
            "sdmc:/3ds/3DSML/store/universal-db-current.unistore"))
        {
            std::snprintf(storePath, sizeof(storePath),
                "sdmc:/3ds/3DSML/store/universal-db-current.unistore");
            LoadStoreCatalog();
        }
    }

    void EditStoreDownloadLimit()
    {
        if (Settings::Current().storeDownloadLimitMiB == 0)
        {
            std::snprintf(storeMessage, sizeof(storeMessage), "Enable a finite limit before editing the size");
            return;
        }
        char value[16] = {};
        std::snprintf(value, sizeof(value), "%lu",
            static_cast<unsigned long>(Settings::Current().storeDownloadLimitMiB));
        SwkbdState keyboard = {};
        swkbdInit(&keyboard, SWKBD_TYPE_NUMPAD, 2, -1);
        swkbdSetHintText(&keyboard, "Maximum download size in MiB (1-4096)");
        swkbdSetButton(&keyboard, SWKBD_BUTTON_LEFT, "Cancel", false);
        swkbdSetButton(&keyboard, SWKBD_BUTTON_RIGHT, "Save", true);
        if (swkbdInputText(&keyboard, value, sizeof(value)) != SWKBD_BUTTON_RIGHT)
            return;
        char* end = nullptr;
        const unsigned long parsed = std::strtoul(value, &end, 10);
        if (!value[0] || !end || *end || parsed < 1 || parsed > 4096)
        {
            std::snprintf(storeMessage, sizeof(storeMessage), "Enter a value from 1 to 4096 MiB");
            return;
        }
        Settings::SetStoreDownloadLimitMiB(static_cast<u32>(parsed));
        std::snprintf(storeMessage, sizeof(storeMessage), "Store download limit saved");
    }

    void EditYacmListingLimit()
    {
        char value[16] = {};
        std::snprintf(value, sizeof(value), "%lu",
            static_cast<unsigned long>(Settings::Current().yacmListingLimit));
        SwkbdState keyboard = {};
        swkbdInit(&keyboard, SWKBD_TYPE_NUMPAD, 2, -1);
        swkbdSetHintText(&keyboard, "Maximum entries (0 = unlimited)");
        swkbdSetButton(&keyboard, SWKBD_BUTTON_LEFT, "Cancel", false);
        swkbdSetButton(&keyboard, SWKBD_BUTTON_RIGHT, "Save", true);
        if (swkbdInputText(&keyboard, value, sizeof(value)) != SWKBD_BUTTON_RIGHT)
            return;
        char* end = nullptr;
        const unsigned long parsed = std::strtoul(value, &end, 10);
        if (!value[0] || !end || *end || parsed > 100000)
        {
            std::snprintf(storeMessage, sizeof(storeMessage), "Enter 0 to 100000 entries");
            return;
        }
        Settings::SetYacmListingLimit(static_cast<u32>(parsed));
        std::snprintf(storeMessage, sizeof(storeMessage), parsed ?
            "YACM listing limit saved" : "YACM listing is unlimited");
    }

    void AddStoreUrl()
    {
        char url[192] = {};
        SwkbdState keyboard = {};
        swkbdInit(&keyboard, SWKBD_TYPE_NORMAL, 2, -1);
        swkbdSetHintText(&keyboard, "UniStore URL");
        swkbdSetButton(&keyboard, SWKBD_BUTTON_LEFT, "Cancel", false);
        swkbdSetButton(&keyboard, SWKBD_BUTTON_RIGHT, "Download", true);
        if (swkbdInputText(&keyboard, url, sizeof(url)) != SWKBD_BUTTON_RIGHT ||
            std::strncmp(url, "https://", 8) != 0)
        {
            std::snprintf(storeMessage, sizeof(storeMessage), "Use an HTTPS repository URL");
            return;
        }
        mkdir("sdmc:/3ds", 0777);
        mkdir("sdmc:/3ds/3DSML", 0777);
        mkdir("sdmc:/3ds/3DSML/store", 0777);
        if (DownloadStoreFile(url, "sdmc:/3ds/3DSML/store/custom.unistore"))
        {
            std::snprintf(storePath, sizeof(storePath),
                "sdmc:/3ds/3DSML/store/custom.unistore");
            LoadStoreCatalog();
        }
    }

    void DrawStore(const UI::Palette& colors)
    {
        UI::DrawText("Store", 18, 16, 0.72f, colors.ink);
        if (storeOptionsOpen && storeSelected >= 0 && storeSelected < storeEntryCount)
        {
            const StoreEntry& entry = storeEntries[storeSelected];
            UI::DrawText(entry.title, 14, 43, 0.40f, colors.accentDark);
            for (int row = 0; row < 8 && row < entry.optionCount; ++row)
            {
                const float y = 69.0f + row * 17.0f;
                if (row == storeOptionSelected) UI::DrawSelection(8, y - 2, 304, 16);
                UI::DrawText(entry.options[row].label, 14, y, 0.35f,
                    row == storeOptionSelected ? colors.panel : colors.ink);
                UI::DrawText(entry.options[row].supported ? "Ready" : "Script",
                    250, y, 0.30f, row == storeOptionSelected ? colors.panel : colors.muted);
            }
            UI::DrawText("A Download   X Queue   B Back", 10, 220, 0.32f, colors.accentDark);
        }
        else if (storeView == 0)
        {
            const char* items[4] = { "Browse catalog", "Select catalog", "Download queue", "Add catalog URL" };
            for (int i = 0; i < 4; ++i)
            {
                const float y = 65.0f + i * 29.0f;
                if (i == storeMenuSelection) UI::DrawSelection(12, y - 3, 296, 23);
                UI::DrawText(items[i], 22, y, 0.46f,
                    i == storeMenuSelection ? colors.panel : colors.ink);
            }
            UI::DrawText(storeLoaded ? storeMessage : "No catalog loaded", 14, 190, 0.32f, colors.muted);
            UI::DrawText("UP/DOWN Select   A Open", 12, 220, 0.33f, colors.accentDark);
        }
        else if (storeView == 1)
        {
            UI::DrawText("Catalog entries", 14, 42, 0.36f, colors.muted);
            for (int row = 0; row < 8; ++row)
            {
                const int index = storeScroll + row;
                if (index >= storeEntryCount) break;
                const float y = 66.0f + row * 17.0f;
                if (index == storeSelected) UI::DrawSelection(8, y - 2, 304, 16);
                UI::DrawText(storeEntries[index].title, 13, y, 0.36f,
                    index == storeSelected ? colors.panel : colors.ink);
                UI::DrawText(storeEntries[index].version, 245, y, 0.30f,
                    index == storeSelected ? colors.panel : colors.muted);
            }
            UI::DrawText("A Options   X Refresh   B Menu", 10, 220, 0.32f, colors.accentDark);
        }
        else if (storeView == 2)
        {
            const char* catalogs[2] = { "Universal-DB", "Custom catalog" };
            for (int i = 0; i < 2; ++i)
            {
                const float y = 80.0f + i * 34.0f;
                if (i == storeMenuSelection) UI::DrawSelection(12, y - 3, 296, 24);
                UI::DrawText(catalogs[i], 22, y, 0.46f,
                    i == storeMenuSelection ? colors.panel : colors.ink);
            }
            UI::DrawText("A Select   X Add URL   B Menu", 10, 220, 0.32f, colors.accentDark);
        }
        else
        {
            UI::DrawText("Download queue", 14, 42, 0.38f, colors.muted);
            for (int row = 0; row < 7 && row < storeQueueCount; ++row)
            {
                const int packed = storeQueue[row];
                const int appIndex = packed / MAX_STORE_OPTIONS;
                const int optionIndex = packed % MAX_STORE_OPTIONS;
                const float y = 67.0f + row * 18.0f;
                if (row == storeQueueSelection) UI::DrawSelection(8, y - 2, 304, 16);
                if (appIndex >= 0 && appIndex < storeEntryCount &&
                    optionIndex < storeEntries[appIndex].optionCount)
                {
                    UI::DrawText(storeEntries[appIndex].title, 12, y, 0.39f,
                        row == storeQueueSelection ? colors.panel : colors.ink);
                    UI::DrawText(storeEntries[appIndex].options[optionIndex].label,
                        178, y, 0.34f, row == storeQueueSelection ? colors.panel : colors.muted);
                }
            }
            UI::DrawText("A Next   Y Install All   X Clear   B Menu", 5, 220, 0.33f, colors.accentDark);
        }
        UI::DrawText(storeMessage, 12, 198, 0.34f, colors.muted);
        if (storeInstallPrompt)
        {
            UI::FillRect(12, 72, 296, 100, colors.line);
            UI::FillRect(14, 74, 292, 96, colors.panel);
            UI::DrawText("Download complete", 26, 84, 0.58f, colors.ink);
            UI::DrawText(storeDownloadedFormat == 1 ?
                "Install the CIA now?" : "Copy 3DSX into /3ds now?", 26, 111, 0.40f, colors.ink);
            UI::DrawText("A Continue   B Keep download", 26, 143, 0.36f, colors.accentDark);
        }
    }

    void DrawHelp(const UI::Palette& colors)
    {
        const char* titles[11] = { "Getting started", "Rosalina", "GodMode9 basics",
            "Dump a game cartridge", "Finish the cartridge dump", "NAND backup: create",
            "NAND backup: copy safely", "NAND backup: store safely", "Installing apps", "Themes", "Safety" };
        const char* lines[11][5] = {
            { "Use .3dsx with Homebrew Launcher.", "Use .cia with a CIA installer.", "START or X quits from the launcher.", "Read each screen's controls.", "" },
            { "L + Down + Select opens Rosalina.", "Use it for screenshots and system tools.", "Key combos can differ by setup.", "Check Luma3DS documentation too.", "" },
            { "Power off the console first.", "Hold START while powering on.", "Choose GodMode9 in the chainloader if shown.", "Do not change NAND files casually.", "" },
            { "Insert the game cartridge.", "Boot GodMode9 with START held.", "Open [C:] GAMECART.", "Select the cartridge's .trim.3ds or .nds file.", "Choose Copy to 0:/gm9/out." },
            { "Wait for the copy to finish.", "The dump is saved in /gm9/out/.", "Hold R + START to power off.", "Copy the dump to your computer.", "Only dump games you own." },
            { "Have at least 1.3 GB free on SD.", "Boot GodMode9; press HOME.", "Choose Scripts > GM9Megascript.", "Open Backup Options > SysNAND Backup.", "Press A to confirm and wait." },
            { "Press A to continue; B to return.", "Choose Exit; relock writes if prompted.", "Open [S:] SYSNAND VIRTUAL.", "Select essential.exefs > Copy to 0:/gm9/out.", "Power off with R + START." },
            { "Put the SD card in your computer.", "Copy the SysNAND .bin and .sha files.", "Also copy essential.exefs from /gm9/out/.", "Keep two verified copies in separate places.", "Delete large SD copies only after checking." },
            { "Copy .3dsx files into /3ds/.", "Use a CIA installer for .cia files.", "Check compatibility and available SD space.", "Keep the console powered during installs.", "" },
            { "Use Anemone for HOME Menu themes.", "Keep theme packs from trusted sources.", "Back up the SD card first.", "Restart HOME Menu after changes.", "" },
            { "Only use software you own or may share.", "Keep backups before system changes.", "Never share NAND or essential.exefs backups.", "Do not interrupt installs without guidance.", "" }
        };
        UI::DrawText("Help", 18, 18, 0.72f, colors.ink);
        UI::DrawText(titles[helpSection], 18, 56, 0.58f, colors.accentDark);
        for (int i = 0; i < 5; ++i)
            if (lines[helpSection][i][0])
                UI::DrawText(lines[helpSection][i], 14, 82 + i * 21, 0.34f, colors.ink);
        char pageText[24] = {};
        std::snprintf(pageText, sizeof(pageText), "%d/11", helpSection + 1);
        UI::DrawText(pageText, 266, 18, 0.36f, colors.muted);
        for (int i = 0; i < 11; ++i)
            UI::FillRect(128.0f + i * 6.0f, 204, 4, 4,
                i == helpSection ? colors.accentDark : colors.line);
        UI::DrawText("LEFT/RIGHT pages   B back", 16, 222, 0.34f, colors.muted);
    }

    bool IsStrokeBreak(const DrawingPoint& point)
    {
        return point.x == STROKE_BREAK && point.y == STROKE_BREAK;
    }

    void EndDrawingStroke()
    {
        if (drawingPointCount > 0 && drawingPointCount < 512 &&
            !IsStrokeBreak(drawingPoints[drawingPointCount - 1]))
            drawingPoints[drawingPointCount++] = { STROKE_BREAK, STROKE_BREAK };
    }

    void AppendDrawingPoint(u16 x, u16 y)
    {
        if (drawingPointCount >= 512)
            return;
        const int previous = drawingPointCount - 1;
        if (previous >= 0 && !IsStrokeBreak(drawingPoints[previous]))
        {
            const int dx = static_cast<int>(x) - drawingPoints[previous].x;
            const int dy = static_cast<int>(y) - drawingPoints[previous].y;
            const int distance = std::abs(dx) > std::abs(dy) ? std::abs(dx) : std::abs(dy);
            const int steps = distance > 2 ? distance / 2 : 1;
            for (int step = 1; step <= steps && drawingPointCount < 512; ++step)
            {
                drawingPoints[drawingPointCount++] = {
                    static_cast<u16>(drawingPoints[previous].x + dx * step / steps),
                    static_cast<u16>(drawingPoints[previous].y + dy * step / steps) };
            }
            return;
        }
        drawingPoints[drawingPointCount++] = { x, y };
    }

    bool InstallCia(const char* path)
    {
        FILE* file = std::fopen(path, "rb");
        if (!file)
        {
            SetStatus("CIA could not be opened");
            return false;
        }
        // AM must be initialized for every install path, including the updater.
        // YACM title browsing initializes AM only temporarily, so do not rely on
        // a previous screen having left the service open.
        Result result = amInit();
        if (R_FAILED(result))
        {
            std::fclose(file);
            std::snprintf(statusMessage, sizeof(statusMessage),
                "AM service init failed: 0x%08lX", static_cast<unsigned long>(result));
            return false;
        }
        Handle ciaHandle = 0;
        // Prefer AM's overwrite transaction so reinstalling an existing title
        // (including the same title version) does not fail with 0xC8E083FC.
        // If no existing title is present, fall back to a normal install.
        result = AM_StartCiaInstallOverwrite(&ciaHandle, MEDIATYPE_SD);
        if (R_FAILED(result))
            result = AM_StartCiaInstall(MEDIATYPE_SD, &ciaHandle);
        if (R_FAILED(result))
        {
            amExit();
            std::fclose(file);
            std::snprintf(statusMessage, sizeof(statusMessage),
                "CIA install start failed: 0x%08lX", static_cast<unsigned long>(result));
            return false;
        }
        installActive = true;
        ScreenOffGuard screenOff;
        aptSetHomeAllowed(false);
        SetStatus("Installing CIA; hold B to cancel");
        u64 offset = 0;
        bool success = true;
        while (true)
        {
            hidScanInput();
            if (hidKeysHeld() & KEY_B)
            {
                success = false;
                std::fclose(file);
                AM_CancelCIAInstall(ciaHandle);
                svcCloseHandle(ciaHandle);
                amExit();
                aptSetHomeAllowed(true);
                installActive = false;
                SetStatus("CIA install cancelled");
                return false;
            }
            const size_t read = std::fread(installBuffer, 1, sizeof(installBuffer), file);
            if (read == 0)
            {
                if (std::ferror(file))
                {
                    success = false;
                    SetStatus("CIA file read failed");
                }
                break;
            }
            u32 written = 0;
            result = FSFILE_Write(ciaHandle, &written, offset, installBuffer,
                static_cast<u32>(read), 0);
            if (R_FAILED(result) || written != read)
            {
                success = false;
                std::snprintf(statusMessage, sizeof(statusMessage),
                    "CIA write failed: 0x%08lX (%lu/%lu bytes)",
                    static_cast<unsigned long>(result),
                    static_cast<unsigned long>(written),
                    static_cast<unsigned long>(read));
                break;
            }
            offset += written;
        }
        std::fclose(file);
        if (!success)
        {
            AM_CancelCIAInstall(ciaHandle);
            svcCloseHandle(ciaHandle);
            amExit();
            aptSetHomeAllowed(true);
            installActive = false;
            if (std::strncmp(statusMessage, "CIA write failed:", 17) != 0 &&
                std::strcmp(statusMessage, "CIA file read failed") != 0)
                SetStatus("CIA data write failed");
            return false;
        }
        result = AM_FinishCiaInstall(ciaHandle);
        svcCloseHandle(ciaHandle);
        amExit();
        aptSetHomeAllowed(true);
        installActive = false;
        if (R_FAILED(result))
        {
            std::snprintf(statusMessage, sizeof(statusMessage),
                "CIA install failed: 0x%08lX", static_cast<unsigned long>(result));
            return false;
        }
        SetStatus("CIA installed successfully");
        return true;
    }

    bool SendAll(int socket, const void* data, size_t length)
    {
        const u8* bytes = static_cast<const u8*>(data);
        while (length > 0)
        {
            const int sent = send(socket, bytes, length, 0);
            if (sent <= 0)
                return false;
            bytes += sent;
            length -= static_cast<size_t>(sent);
        }
        return true;
    }

    bool ReceiveAll(int socket, void* data, size_t length, bool cancelOnB = false)
    {
        u8* bytes = static_cast<u8*>(data);
        while (length > 0)
        {
            if (cancelOnB)
            {
                hidScanInput();
                if (hidKeysHeld() & KEY_B) { SetStatus("Nearby receive cancelled"); return false; }
            }
            const int received = recv(socket, bytes, length, 0);
            if (received < 0 && cancelOnB && (errno == EAGAIN || errno == EWOULDBLOCK))
            {
                svcSleepThread(10000000);
                continue;
            }
            if (received <= 0) return false;
            bytes += received;
            length -= static_cast<size_t>(received);
        }
        return true;
    }

    bool StartSoc()
    {
        return Network::AcquireSockets();
    }

    void StopSoc()
    {
        Network::ReleaseSockets();
    }

    void SendNearbyCia()
    {
        ScreenOffGuard screenOff;
        if (selectedEntry >= entryCount || entries[selectedEntry].directory ||
            !IsCia(entries[selectedEntry].name))
        {
            SetStatus("Select a CIA before sending");
            return;
        }
        char address[16] = {};
        SwkbdState keyboard = {};
        swkbdInit(&keyboard, SWKBD_TYPE_NUMPAD, 2, -1);
        swkbdSetHintText(&keyboard, "Receiver IPv4 address");
        swkbdSetButton(&keyboard, SWKBD_BUTTON_LEFT, "Cancel", false);
        swkbdSetButton(&keyboard, SWKBD_BUTTON_RIGHT, "Send", true);
        if (swkbdInputText(&keyboard, address, sizeof(address)) != SWKBD_BUTTON_RIGHT ||
            address[0] == '\0')
        {
            SetStatus("Nearby send cancelled");
            return;
        }
        char path[192] = {};
        BuildChildPath(path, sizeof(path), currentPath, entries[selectedEntry].name);
        struct stat info = {};
        if (stat(path, &info) != 0 || info.st_size <= 0 ||
            static_cast<u64>(info.st_size) > MAX_TRANSFER_SIZE)
        {
            SetStatus("CIA is too large or unavailable");
            return;
        }
        if (!StartSoc())
        {
            SetStatus("Network service unavailable");
            return;
        }
        const int socketFd = socket(AF_INET, SOCK_STREAM, 0);
        struct sockaddr_in destination = {};
        destination.sin_family = AF_INET;
        destination.sin_port = htons(TRANSFER_PORT);
        const bool validAddress = inet_aton(address, &destination.sin_addr) != 0;
        bool success = socketFd >= 0 && validAddress && connect(socketFd,
            reinterpret_cast<struct sockaddr*>(&destination), sizeof(destination)) == 0;
        FILE* file = success ? std::fopen(path, "rb") : nullptr;
        const u32 size = static_cast<u32>(info.st_size);
        const u16 nameLength = static_cast<u16>(std::strlen(entries[selectedEntry].name));
        u32 sentBytes = 0;
        if (file && success)
        {
            success = SendAll(socketFd, "3DSMLCIA", 8) &&
                SendAll(socketFd, &size, sizeof(size)) &&
                SendAll(socketFd, &nameLength, sizeof(nameLength)) &&
                SendAll(socketFd, entries[selectedEntry].name, nameLength);
            while (success && sentBytes < size)
            {
                hidScanInput();
                if (hidKeysHeld() & KEY_B)
                {
                    success = false;
                    SetStatus("Nearby send cancelled");
                    break;
                }
                const u32 remaining = size - sentBytes;
                const size_t request = remaining < sizeof(installBuffer) ?
                    remaining : sizeof(installBuffer);
                const size_t read = std::fread(installBuffer, 1, request, file);
                if (read == 0 || std::ferror(file))
                {
                    success = false;
                    break;
                }
                success = SendAll(socketFd, installBuffer, read);
                sentBytes += static_cast<u32>(read);
            }
            if (sentBytes != size)
                success = false;
        }
        else
            success = false;
        if (file)
            std::fclose(file);
        if (socketFd >= 0)
            close(socketFd);
        StopSoc();
        if (success)
            SetStatus("CIA sent nearby");
        else if (std::strcmp(statusMessage, "Nearby send cancelled") != 0)
            SetStatus("Nearby send failed");
    }

    bool IsSafeTransferName(const char* name)
    {
        if (!name || !name[0] || std::strcmp(name, ".") == 0 ||
            std::strcmp(name, "..") == 0)
            return false;
        for (const char* cursor = name; *cursor; ++cursor)
        {
            const char c = *cursor;
            const bool safe = (c >= 'a' && c <= 'z') ||
                (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') ||
                c == '.' || c == '-' || c == '_';
            if (!safe)
                return false;
        }
        return true;
    }

    void ReceiveNearbyCia()
    {
        ScreenOffGuard screenOff;
        if (!StartSoc())
        {
            SetStatus("Network service unavailable");
            return;
        }
        const int listener = socket(AF_INET, SOCK_STREAM, 0);
        struct sockaddr_in address = {};
        address.sin_family = AF_INET;
        address.sin_port = htons(TRANSFER_PORT);
        address.sin_addr.s_addr = INADDR_ANY;
        bool success = listener >= 0 && bind(listener,
            reinterpret_cast<struct sockaddr*>(&address), sizeof(address)) == 0 &&
            listen(listener, 1) == 0;
        if (success)
        {
            const int flags = fcntl(listener, F_GETFL, 0);
            fcntl(listener, F_SETFL, flags | O_NONBLOCK);
            SetStatus("Waiting for CIA on port 5050; B cancels");
        }
        int connection = -1;
        for (int frame = 0; success && frame < 1800 && connection < 0; ++frame)
        {
            hidScanInput();
            if (hidKeysHeld() & KEY_B)
            {
                success = false;
                SetStatus("Nearby receive cancelled");
                break;
            }
            connection = accept(listener, nullptr, nullptr);
            if (connection < 0)
                svcSleepThread(10000000);
        }
        if (success && connection >= 0)
        {
            const int connectionFlags = fcntl(connection, F_GETFL, 0);
            if (connectionFlags >= 0) fcntl(connection, F_SETFL, connectionFlags | O_NONBLOCK);
            char magic[8] = {};
            u32 size = 0;
            u16 nameLength = 0;
            success = ReceiveAll(connection, magic, sizeof(magic), true) &&
                std::memcmp(magic, "3DSMLCIA", 8) == 0 &&
                ReceiveAll(connection, &size, sizeof(size), true) &&
                ReceiveAll(connection, &nameLength, sizeof(nameLength), true) &&
                nameLength > 0 && nameLength < 48 &&
                size > 0 && size <= MAX_TRANSFER_SIZE;
            char name[48] = {};
            if (success)
                success = ReceiveAll(connection, name, nameLength, true) &&
                    IsSafeTransferName(name) && IsCia(name);

            mkdir("sdmc:/3ds", 0777);
            mkdir("sdmc:/3ds/3DSML", 0777);
            mkdir("sdmc:/3ds/3DSML/inbox", 0777);
            char path[192] = {};
            char temporaryPath[208] = {};
            if (success)
            {
                BuildChildPath(path, sizeof(path), "sdmc:/3ds/3DSML/inbox", name);
                std::snprintf(temporaryPath, sizeof(temporaryPath), "%s.part", path);
            }
            FILE* file = success ? std::fopen(temporaryPath, "wb") : nullptr;
            if (success && !file)
                success = false;
            u32 remaining = size;
            while (file && remaining > 0)
            {
                const u32 chunk = remaining < sizeof(installBuffer) ?
                    remaining : sizeof(installBuffer);
                if (!ReceiveAll(connection, installBuffer, chunk, true) ||
                    std::fwrite(installBuffer, 1, chunk, file) != chunk)
                {
                    success = false;
                    break;
                }
                remaining -= chunk;
            }
            if (file && std::fclose(file) != 0)
                success = false;
            if (remaining != 0)
                success = false;
            if (success)
            {
                std::remove(path);
                success = std::rename(temporaryPath, path) == 0;
            }
            if (!success && temporaryPath[0])
                std::remove(temporaryPath);
            if (success)
                SetStatus("CIA received in 3DSML inbox");
        }
        if (connection >= 0)
            close(connection);
        if (listener >= 0)
            close(listener);
        StopSoc();
        if (!success && std::strcmp(statusMessage, "Nearby receive cancelled") != 0)
            SetStatus("Nearby receive failed; partial file removed");
    }

    void BuildChildPath(char* output, unsigned outputSize, const char* path, const char* name);
    bool IsCia(const char* name);
    void QueueSelected();
    void LoadDirectory(const char* path);

    bool IsNumericTitle(const char* productCode)
    {
        if (!productCode || productCode[0] == '\0')
            return true;
        for (const char* cursor = productCode; *cursor; ++cursor)
            if (*cursor < '0' || *cursor > '9')
                return false;
        return true;
    }

    void LoadInstalledTitles()
    {
        installedTitleCount = 0;
        if (R_FAILED(amInit()))
        {
            titlesLoaded = true;
            SetStatus("Title service unavailable");
            return;
        }
        u32 total = 0;
        if (R_FAILED(AM_GetTitleCount(MEDIATYPE_SD, &total)))
        {
            amExit();
            titlesLoaded = true;
            SetStatus("Could not read installed-title count");
            return;
        }
        const u32 count = total < MAX_INSTALLED_TITLES ? total : MAX_INSTALLED_TITLES;
        if (total > MAX_INSTALLED_TITLES)
        {
            char limitMessage[64] = {};
            std::snprintf(limitMessage, sizeof(limitMessage),
                "Showing first %d of %lu SD titles", MAX_INSTALLED_TITLES,
                static_cast<unsigned long>(total));
            SetStatus(limitMessage);
        }
        u64 titleIds[MAX_INSTALLED_TITLES] = {};
        u32 read = 0;
        if (R_FAILED(AM_GetTitleList(&read, MEDIATYPE_SD, count, titleIds)))
        {
            amExit();
            titlesLoaded = true;
            SetStatus("Could not list SD titles");
            return;
        }
        AM_TitleInfo info[MAX_INSTALLED_TITLES] = {};
        if (R_FAILED(AM_GetTitleInfo(MEDIATYPE_SD, read, titleIds, info)))
        {
            amExit();
            titlesLoaded = true;
            SetStatus("Could not read SD title metadata");
            return;
        }
        for (u32 index = 0; index < read && installedTitleCount < MAX_INSTALLED_TITLES; ++index)
        {
            char productCode[16] = {};
            AM_GetTitleProductCode(MEDIATYPE_SD, titleIds[index], productCode);
            if (hideNumericTitles && IsNumericTitle(productCode))
                continue;
            InstalledTitle& output = installedTitles[installedTitleCount++];
            output.titleId = info[index].titleID;
            output.size = info[index].size;
            output.version = info[index].version;
            output.type = info[index].titleType;
            if (productCode[0])
                std::snprintf(output.productCode, sizeof(output.productCode), "%.*s",
                    static_cast<int>(sizeof(output.productCode) - 1), productCode);
            else
                std::snprintf(output.productCode, sizeof(output.productCode), "%016llX",
                    static_cast<unsigned long long>(titleIds[index]));
        }
        amExit();
        selectedTitle = installedTitleCount > 0 ?
            (selectedTitle < installedTitleCount ? selectedTitle : installedTitleCount - 1) : 0;
        titleScroll = selectedTitle > 9 ? selectedTitle - 9 : 0;
        titlesLoaded = true;
    }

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
            AudioBackend::Shutdown();
            ndspReady = false;
        }
        musicPaused = false;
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
        u16 blockAlign = 0;
        u16 format = 0;
        u32 sampleRate = 0;
        u32 dataOffset = 0;
        u32 dataSize = 0;
        u32 offset = 12;
        while (offset + 8 <= fileSize)
        {
            const u8* chunk = wavAllocation + offset;
            const u32 chunkSize = ReadU32(chunk + 4);
            const u32 remaining = fileSize - offset - 8;
            if (chunkSize > remaining || ((chunkSize & 1) && chunkSize + 1 > remaining))
                break;
            const u32 next = offset + 8 + chunkSize + (chunkSize & 1);
            if (std::memcmp(chunk, "fmt ", 4) == 0 && chunkSize >= 16)
            {
                format = ReadU16(chunk + 8);
                channels = ReadU16(chunk + 10);
                sampleRate = ReadU32(chunk + 12);
                blockAlign = ReadU16(chunk + 20);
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
            blockAlign != channels * 2 || sampleRate < 8000 || sampleRate > 48000 ||
            dataOffset == 0 || dataSize == 0 || dataSize > fileSize - dataOffset ||
            dataSize % blockAlign != 0)
        {
            StopWav();
            std::snprintf(musicMessage, sizeof(musicMessage),
                "Only 16-bit PCM WAV is supported");
            return false;
        }
        if (!AudioBackend::Initialize())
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
        mix[0] = static_cast<float>(musicVolume) / 10.0f;
        mix[1] = static_cast<float>(musicVolume) / 10.0f;
        ndspChnSetMix(0, mix);
        DSP_FlushDataCache(wavAllocation + dataOffset, dataSize);
        wavDataOffset = dataOffset;
        wavDataSize = dataSize;
        wavChannels = channels;
        wavBuffer.data_vaddr = wavAllocation + dataOffset;
        wavBuffer.nsamples = dataSize / (2 * channels);
        ndspChnWaveBufAdd(0, &wavBuffer);
        std::snprintf(musicMessage, sizeof(musicMessage), "Playing 16-bit PCM WAV");
        return true;
    }

    void SyncImportedThemeMusic(bool inModule, u8 activeModule)
    {
        if (!themePrefsLoadedForAudio)
        {
            ImportedThemePrefs::Load();
            themePrefsLoadedForAudio = true;
        }
        const bool isMusicModule = inModule &&
            activeModule == static_cast<u8>(Launcher::App::Music);
        if (isMusicModule)
        {
            if (themeMusicActive)
                AudioDecoder::Stop();
            themeMusicActive = false;
            themeMusicPath[0] = 0;
            wasMusicModule = true;
            return;
        }
        if (wasMusicModule)
        {
            StopWav();
            AudioDecoder::Stop();
            musicPaused = false;
            wasMusicModule = false;
        }

        const char* folder = ImportedThemePrefs::ForModule(
            inModule ? activeModule : 0);
        char requestedPath[224] = {};
        if (folder && *folder)
            std::snprintf(requestedPath, sizeof(requestedPath),
                "sdmc:/3ds/3DSML/themes/%.47s/music.bcstm", folder);
        if (std::strcmp(requestedPath, themeMusicPath) == 0)
            return;

        if (themeMusicActive)
            AudioDecoder::Stop();
        themeMusicActive = false;
        std::snprintf(themeMusicPath, sizeof(themeMusicPath), "%s", requestedPath);
        if (!requestedPath[0])
            return;

        struct stat info = {};
        if (stat(requestedPath, &info) == 0 && S_ISREG(info.st_mode) &&
            info.st_size > 0)
            themeMusicActive = AudioDecoder::Play(requestedPath);
    }

    bool MusicIsFavorite(const char* path)
    {
        for (int i = 0; i < musicFavoriteCount; ++i)
            if (std::strcmp(musicFavorites[i], path) == 0) return true;
        return false;
    }

    void SaveMusicList(const char* path, char list[][224], int count)
    {
        FILE* file = std::fopen(path, "wb");
        if (!file) return;
        for (int i = 0; i < count; ++i)
            if (list[i][0]) std::fprintf(file, "%s\n", list[i]);
        std::fclose(file);
    }

    void LoadMusicLists()
    {
        musicFavoriteCount = musicQueueCount = musicRecentCount = 0;
        const char* paths[] = {
            "sdmc:/3ds/3DSML/music/favorites.m3u",
            "sdmc:/3ds/3DSML/music/queue.m3u",
            "sdmc:/3ds/3DSML/music/recent.m3u"
        };
        char (*lists[])[224] = {musicFavorites, musicQueue, musicRecent};
        int* counts[] = {&musicFavoriteCount, &musicQueueCount, &musicRecentCount};
        const int limits[] = {MAX_MUSIC_FAVORITES, MAX_MUSIC_QUEUE, 10};
        for (int p = 0; p < 3; ++p)
        {
            FILE* file = std::fopen(paths[p], "rb");
            if (!file) continue;
            char line[256] = {};
            while (*counts[p] < limits[p] && std::fgets(line, sizeof(line), file))
            {
                size_t n = std::strlen(line);
                while (n && (line[n - 1] == '\n' || line[n - 1] == '\r')) line[--n] = 0;
                if (!n || line[0] == '#') continue;
                if (std::strncmp(line, "sdmc:/", 6) != 0) continue;
                std::snprintf(lists[p][(*counts[p])++], 224, "%s", line);
            }
            std::fclose(file);
        }
    }

    void SaveMusicLists()
    {
        SaveMusicList("sdmc:/3ds/3DSML/music/favorites.m3u", musicFavorites, musicFavoriteCount);
        SaveMusicList("sdmc:/3ds/3DSML/music/queue.m3u", musicQueue, musicQueueCount);
        SaveMusicList("sdmc:/3ds/3DSML/music/recent.m3u", musicRecent, musicRecentCount);
    }

    void ToggleMusicFavorite()
    {
        if (musicSelected < 0 || musicSelected >= musicEntryCount) return;
        const char* path = musicEntries[musicSelected].path;
        for (int i = 0; i < musicFavoriteCount; ++i)
            if (std::strcmp(musicFavorites[i], path) == 0)
            {
                for (int j = i; j + 1 < musicFavoriteCount; ++j)
                    std::memcpy(musicFavorites[j], musicFavorites[j + 1], 224);
                --musicFavoriteCount;
                musicFavorites[musicFavoriteCount][0] = 0;
                SaveMusicLists();
                std::snprintf(musicMessage, sizeof(musicMessage), "Removed favorite");
                return;
            }
        if (musicFavoriteCount >= MAX_MUSIC_FAVORITES)
        {
            std::snprintf(musicMessage, sizeof(musicMessage), "Favorites list full");
            return;
        }
        std::snprintf(musicFavorites[musicFavoriteCount++], 224, "%s", path);
        SaveMusicLists();
        std::snprintf(musicMessage, sizeof(musicMessage), "Added favorite");
    }

    void QueueMusicPath(const char* path)
    {
        if (!path || !*path) return;
        for (int i = 0; i < musicQueueCount; ++i)
            if (std::strcmp(musicQueue[i], path) == 0)
            {
                std::snprintf(musicMessage, sizeof(musicMessage), "Already queued");
                return;
            }
        if (musicQueueCount >= MAX_MUSIC_QUEUE)
        {
            std::snprintf(musicMessage, sizeof(musicMessage), "Queue is full");
            return;
        }
        std::snprintf(musicQueue[musicQueueCount++], 224, "%s", path);
        SaveMusicLists();
        std::snprintf(musicMessage, sizeof(musicMessage), "Added to queue");
    }

    void AddMusicRecent(const char* path)
    {
        if (!path || !*path) return;
        for (int i = 0; i < musicRecentCount; ++i)
            if (std::strcmp(musicRecent[i], path) == 0)
            {
                for (int j = i; j > 0; --j) std::memcpy(musicRecent[j], musicRecent[j - 1], 224);
                std::snprintf(musicRecent[0], 224, "%s", path);
                SaveMusicLists();
                return;
            }
        if (musicRecentCount < 10) ++musicRecentCount;
        for (int i = musicRecentCount - 1; i > 0; --i)
            std::memcpy(musicRecent[i], musicRecent[i - 1], 224);
        std::snprintf(musicRecent[0], 224, "%s", path);
        SaveMusicLists();
    }

    bool PlayMusicPath(const char* path)
    {
        if (!path || !*path) return false;
        const char* extension = std::strrchr(path, '.');
        const AudioBackend::Mode audioMode = AudioBackend::GetMode();
        if (audioMode == AudioBackend::Mode::Disabled)
        {
            std::snprintf(musicPendingPath, sizeof(musicPendingPath), "%s", path);
            musicAudioPrompt = MusicAudioPrompt::Setup;
            UI::ShowPopup("Audio setup needed",
                AudioBackend::FirmwareDumpExists() ?
                "Choose an audio method before playing.\n\nA: Enable OpenDSP\nX: Use DSP dump\nB: Cancel" :
                "Choose an audio method before playing.\n\nA: Enable OpenDSP\nX: Dump DSP firmware\nB: Cancel");
            return false;
        }
        const bool needsOpenDsp = extension &&
            (!strcasecmp(extension, ".mp3") || !strcasecmp(extension, ".ogg") ||
             !strcasecmp(extension, ".opus") || !strcasecmp(extension, ".aac") ||
             !strcasecmp(extension, ".opuz") || !strcasecmp(extension, ".msu"));
        if (needsOpenDsp && audioMode == AudioBackend::Mode::FirmwareDump)
        {
            std::snprintf(musicPendingPath, sizeof(musicPendingPath), "%s", path);
            musicAudioPrompt = MusicAudioPrompt::OpenDspRequired;
            bool isNew3DS = false;
            const bool supportsOpenDsp = R_SUCCEEDED(APT_CheckNew3DS(&isNew3DS)) && isNew3DS;
            UI::ShowPopup("OpenDSP required", supportsOpenDsp ?
                "This audio format needs OpenDSP.\n\nA: Enable OpenDSP\nB: Ignore" :
                "MP3/Ogg/Opus playback needs OpenDSP, which is unavailable on Original 3DS.\n\nUse PCM WAV, BCSTM, or AAC-LC M4A with a DSP dump.");
            return false;
        }
        StopWav();
        AudioDecoder::Stop();
        const char* dot = std::strrchr(path, '.');
        bool ok = false;
        if (dot && strcasecmp(dot, ".wav") == 0)
            ok = PlayWav(path);
        else
        {
            ok = AudioDecoder::Play(path);
            std::snprintf(musicMessage, sizeof(musicMessage), "%s", AudioDecoder::Message());
        }
        if (ok)
        {
            if (!ndspReady) AudioDecoder::SetVolume(static_cast<float>(musicVolume) / 10.0f);
            std::snprintf(musicCurrentPath, sizeof(musicCurrentPath), "%s", path);
            musicPaused = false;
            AddMusicRecent(path);
        }
        else
        {
            musicCurrentPath[0] = 0;
            UI::ShowPopup("Could not play track", musicMessage[0] ?
                musicMessage : "The selected audio file could not be started.");
        }
        return ok;
    }

    void PrepareMusicArtwork();

    void ActivateMusicSelection()
    {
        if (musicSelected < 0 || musicSelected >= musicEntryCount) return;
        PrepareMusicArtwork();
        PlayMusicPath(musicEntries[musicSelected].path);
    }

    void SeekWav(bool forward)
    {
        if (!ndspReady || !wavAllocation || !wavDataSize || !wavChannels)
        {
            if (AudioDecoder::SeekRelative(forward))
                std::snprintf(musicMessage, sizeof(musicMessage), "Seeked stream position");
            else
                std::snprintf(musicMessage, sizeof(musicMessage),
                    "This format cannot seek in that direction");
            return;
        }
        const u32 block = static_cast<u32>(wavChannels) * 2;
        const u32 step = wavDataSize / 10;
        const u32 current = static_cast<u32>(
            reinterpret_cast<const u8*>(wavBuffer.data_vaddr) - (wavAllocation + wavDataOffset));
        u32 target = forward ? current + step : (current > step ? current - step : 0);
        if (target >= wavDataSize) target = wavDataSize > block ? wavDataSize - block : 0;
        target -= target % block;
        ndspChnWaveBufClear(0);
        std::memset(&wavBuffer, 0, sizeof(wavBuffer));
        wavBuffer.data_vaddr = wavAllocation + wavDataOffset + target;
        wavBuffer.nsamples = (wavDataSize - target) / block;
        DSP_FlushDataCache(wavBuffer.data_vaddr, wavDataSize - target);
        ndspChnWaveBufAdd(0, &wavBuffer);
        std::snprintf(musicMessage, sizeof(musicMessage), "Seek %u%%",
            static_cast<unsigned>((target * 100ULL) / wavDataSize));
    }

    void AdvanceMusic()
    {
        if (musicRepeatMode == 2 && musicCurrentPath[0])
        {
            PlayMusicPath(musicCurrentPath);
            return;
        }
        if (musicQueueCount > 0)
        {
            char next[224] = {};
            std::snprintf(next, sizeof(next), "%s", musicQueue[0]);
            for (int i = 0; i + 1 < musicQueueCount; ++i)
                std::memcpy(musicQueue[i], musicQueue[i + 1], 224);
            --musicQueueCount;
            musicQueue[musicQueueCount][0] = 0;
            SaveMusicLists();
            PlayMusicPath(next);
            return;
        }
        if (musicEntryCount <= 0) return;
        int next = musicSelected + 1;
        if (musicShuffle && musicEntryCount > 1)
        {
            next = std::rand() % musicEntryCount;
            if (next == musicSelected) next = (next + 1) % musicEntryCount;
        }
        else if (next >= musicEntryCount)
        {
            if (musicRepeatMode == 1) next = 0;
            else return;
        }
        musicSelected = next;
        PlayMusicPath(musicEntries[musicSelected].path);
    }

    bool HasAudioExtension(const char* name)
    {
        const char* dot = std::strrchr(name, '.');
        if (!dot) return false;
        return std::strcmp(dot, ".mp3") == 0 || std::strcmp(dot, ".MP3") == 0 ||
            std::strcmp(dot, ".aac") == 0 || std::strcmp(dot, ".AAC") == 0 ||
            std::strcmp(dot, ".opus") == 0 || std::strcmp(dot, ".OPUS") == 0 ||
            std::strcmp(dot, ".opuz") == 0 || std::strcmp(dot, ".OPUZ") == 0 ||
            std::strcmp(dot, ".msu") == 0 || std::strcmp(dot, ".MSU") == 0 ||
            std::strcmp(dot, ".wav") == 0 || std::strcmp(dot, ".WAV") == 0 ||
            std::strcmp(dot, ".ogg") == 0 || std::strcmp(dot, ".OGG") == 0 ||
            std::strcmp(dot, ".m4a") == 0 || std::strcmp(dot, ".M4A") == 0 ||
            std::strcmp(dot, ".bcstm") == 0 || std::strcmp(dot, ".BCSTM") == 0;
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
            if (!statSucceeded || !S_ISREG(info.st_mode))
                continue;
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

    void ReadMusicMetadata(SimpleEntry& entry)
    {
        MusicMetadata::Read(entry.path, entry.name, &entry.metadata);
        std::snprintf(entry.title, sizeof(entry.title), "%s", entry.metadata.title);
        std::snprintf(entry.artist, sizeof(entry.artist), "%s", entry.metadata.artist);
        entry.metadataLoaded = true;
    }

    void CloseMusicScanDirectories()
    {
        while (musicScanDepth > 0)
        {
            --musicScanDepth;
            if (musicScanDirectories[musicScanDepth])
                closedir(musicScanDirectories[musicScanDepth]);
            musicScanDirectories[musicScanDepth] = nullptr;
            musicScanPaths[musicScanDepth][0] = 0;
        }
    }

    void FinishMusicScan()
    {
        CloseMusicScanDirectories();
        for (int i = 0; i < musicEntryCount; ++i)
            for (int j = i + 1; j < musicEntryCount; ++j)
                if (std::strcmp(musicEntries[i].path, musicEntries[j].path) > 0)
                {
                    const SimpleEntry temp = musicEntries[i];
                    musicEntries[i] = musicEntries[j];
                    musicEntries[j] = temp;
                }

        musicSelected = musicEntryCount > 0 ?
            (musicSelected < musicEntryCount ? musicSelected : musicEntryCount - 1) : 0;
        if (musicSelected < musicScroll)
            musicScroll = musicSelected;
        if (musicSelected >= musicScroll + 7)
            musicScroll = musicSelected - 6;
        if (musicScroll < 0)
            musicScroll = 0;
        const int maxScroll = musicEntryCount > 7 ? musicEntryCount - 7 : 0;
        if (musicScroll > maxScroll)
            musicScroll = maxScroll;
        musicScanActive = false;
        musicLoaded = true;
    }

    void StartMusicScan()
    {
        CloseMusicScanDirectories();
        musicEntryCount = 0;
        std::memset(musicEntries, 0, sizeof(musicEntries));
        musicScanVisited = 0;
        musicLoaded = false;
        musicArtworkTrack[0] = 0;
        musicArtworkRgbPath[0] = 0;
        mkdir("sdmc:/3ds", 0777);
        mkdir("sdmc:/3ds/3DSML", 0777);
        mkdir("sdmc:/3ds/3DSML/music", 0777);
        LoadMusicLists();
        if (musicQueueCount == 0)
        {
            FILE* playlist = std::fopen("sdmc:/3ds/3DSML/music/playlist.m3u", "rb");
            if (playlist)
            {
                char line[256] = {};
                while (musicQueueCount < MAX_MUSIC_QUEUE && std::fgets(line, sizeof(line), playlist))
                {
                    size_t n = std::strlen(line);
                    while (n && (line[n - 1] == '\n' || line[n - 1] == '\r')) line[--n] = 0;
                    if (n && line[0] != '#' && std::strncmp(line, "sdmc:/", 6) == 0)
                        std::snprintf(musicQueue[musicQueueCount++], 224, "%s", line);
                }
                std::fclose(playlist);
            }
        }
        DIR* root = opendir("sdmc:/3ds/3DSML/music");
        if (!root)
        {
            FinishMusicScan();
            return;
        }
        musicScanDirectories[0] = root;
        std::snprintf(musicScanPaths[0], sizeof(musicScanPaths[0]), "%s",
            "sdmc:/3ds/3DSML/music");
        musicScanDepth = 1;
        musicScanActive = true;
    }

    void CancelMusicScan()
    {
        CloseMusicScanDirectories();
        musicScanActive = false;
        musicLoaded = false;
    }

    void ProcessMusicScanBatch()
    {
        // Keep filesystem work bounded so the menu can render between batches.
        unsigned budget = 4;
        while (musicScanActive && musicScanDepth > 0 && budget > 0)
        {
            const unsigned level = musicScanDepth - 1;
            dirent* item = readdir(musicScanDirectories[level]);
            if (!item)
            {
                closedir(musicScanDirectories[level]);
                musicScanDirectories[level] = nullptr;
                musicScanPaths[level][0] = 0;
                --musicScanDepth;
                continue;
            }
            if (item->d_name[0] == '.')
                continue;
            --budget;
            ++musicScanVisited;

            char childPath[224] = {};
            const int pathLength = std::snprintf(childPath, sizeof(childPath),
                "%s/%s", musicScanPaths[level], item->d_name);
            if (pathLength <= 0 || static_cast<size_t>(pathLength) >= sizeof(childPath))
                continue;

            struct stat info = {};
            if (lstat(childPath, &info) != 0)
                continue;
            if (S_ISDIR(info.st_mode))
            {
                if (musicScanDepth >= MAX_MUSIC_SCAN_DEPTH)
                    continue;
                DIR* child = opendir(childPath);
                if (!child)
                    continue;
                const unsigned childLevel = musicScanDepth++;
                musicScanDirectories[childLevel] = child;
                std::snprintf(musicScanPaths[childLevel],
                    sizeof(musicScanPaths[childLevel]), "%s", childPath);
                continue;
            }
            if (!S_ISREG(info.st_mode) || !HasAudioExtension(item->d_name) ||
                musicEntryCount >= MAX_MUSIC_ENTRIES)
                continue;

            SimpleEntry& entry = musicEntries[musicEntryCount++];
            std::snprintf(entry.name, sizeof(entry.name), "%.*s",
                static_cast<int>(sizeof(entry.name) - 1), item->d_name);
            std::snprintf(entry.path, sizeof(entry.path), "%s", childPath);
            std::snprintf(entry.title, sizeof(entry.title), "%s", entry.name);
            entry.artist[0] = 0;
            entry.size = info.st_size > 0 ? static_cast<u64>(info.st_size) : 0;
            // Metadata and cover decoding are deferred until a track is selected.
        }

        if (musicScanActive && (musicScanDepth == 0 ||
            musicEntryCount >= MAX_MUSIC_ENTRIES))
            FinishMusicScan();
    }

    void PrepareMusicArtwork()
    {
        if (musicSelected < 0 || musicSelected >= musicEntryCount)
        {
            musicArtworkTrack[0] = 0;
            musicArtworkRgbPath[0] = 0;
            return;
        }
        const char* selectedPath = musicEntries[musicSelected].path;
        if (std::strcmp(selectedPath, musicArtworkTrack) == 0) return;
        std::snprintf(musicArtworkTrack, sizeof(musicArtworkTrack), "%s", selectedPath);
        musicArtworkRgbPath[0] = 0;
        // Cache each converted cover by track path so revisiting a song does
        // not repeatedly parse its tags, decompress JPEG, and upload textures.
        u32 hash = 2166136261u;
        for (const unsigned char* p = reinterpret_cast<const unsigned char*>(selectedPath); *p; ++p)
            hash = (hash ^ *p) * 16777619u;
        char output[224] = {};
        std::snprintf(output, sizeof(output),
            "sdmc:/3ds/3DSML/music/.cover-%08lx.rgb565", static_cast<unsigned long>(hash));
        struct stat cached = {};
        if (stat(output, &cached) == 0 && cached.st_size == 240 * 240 * 2)
        {
            std::snprintf(musicArtworkRgbPath, sizeof(musicArtworkRgbPath), "%s", output);
            return;
        }
        const char* slash = std::strrchr(selectedPath, '/');
        if (!slash) return;
        char candidate[224] = {};
        char embedded[224] = {};
        std::snprintf(embedded, sizeof(embedded),
            "sdmc:/3ds/3DSML/music/.embedded-%08lx.img", static_cast<unsigned long>(hash));
        if (MusicMetadata::ExtractCover(selectedPath, embedded))
            std::snprintf(candidate, sizeof(candidate), "%s", embedded);
        else
        {
            const int folderLength = static_cast<int>(slash - selectedPath);
            const char* names[] = {"cover.png", "cover.jpg", "cover.jpeg",
                "folder.png", "folder.jpg", "front.png", "front.jpg",
                "album.png", "album.jpg", "artwork.png", "artwork.jpg",
                "AlbumArt.png", "AlbumArt.jpg"};
            struct stat info = {};
            for (unsigned i = 0; i < sizeof(names) / sizeof(names[0]); ++i)
            {
                std::snprintf(candidate, sizeof(candidate), "%.*s/%s",
                    folderLength, selectedPath, names[i]);
                if (stat(candidate, &info) == 0 && S_ISREG(info.st_mode) && info.st_size > 0)
                    break;
                candidate[0] = 0;
            }
        }
        if (!candidate[0]) return;
        char error[96] = {};
        if (ThemeAssets::ConvertImageToRgb565(candidate, output, 240, 240, true,
            error, sizeof(error)))
            std::snprintf(musicArtworkRgbPath, sizeof(musicArtworkRgbPath), "%s", output);
    }

    // Music loading is performed incrementally by ProcessMusicScanBatch().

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
        if (noteSelected < noteScroll)
            noteScroll = noteSelected;
        if (noteSelected >= noteScroll + 8)
            noteScroll = noteSelected - 7;
        if (noteScroll < 0)
            noteScroll = 0;
        const int maxScroll = noteEntryCount > 8 ? noteEntryCount - 8 : 0;
        if (noteScroll > maxScroll)
            noteScroll = maxScroll;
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
                    std::fseek(file, 0, SEEK_END);
                    const long fileSize = std::ftell(file);
                    std::rewind(file);
                    u16 storedCount = 0;
                    if (fileSize >= static_cast<long>(sizeof(storedCount)) &&
                        std::fread(&storedCount, sizeof(storedCount), 1, file) == 1 &&
                        storedCount <= 512 &&
                        fileSize == static_cast<long>(sizeof(storedCount) +
                            storedCount * sizeof(DrawingPoint)))
                    {
                        if (std::fread(drawingPoints, sizeof(DrawingPoint),
                            storedCount, file) == storedCount)
                            drawingPointCount = storedCount;
                    }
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
        if (std::fwrite(&count, sizeof(count), 1, file) != 1 ||
            std::fwrite(drawingPoints, sizeof(DrawingPoint), drawingPointCount, file) !=
                static_cast<size_t>(drawingPointCount))
        {
            std::fclose(file);
            SetStatus("Could not write drawing");
            return;
        }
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

    void RenameNote()
    {
        if (noteSelected >= noteEntryCount)
            return;
        char name[48] = {};
        std::snprintf(name, sizeof(name), "%s", noteEntries[noteSelected].name);
        SwkbdState keyboard = {};
        swkbdInit(&keyboard, SWKBD_TYPE_NORMAL, 2, -1);
        swkbdSetHintText(&keyboard, "New note filename");
        swkbdSetInitialText(&keyboard, name);
        swkbdSetButton(&keyboard, SWKBD_BUTTON_LEFT, "Cancel", false);
        swkbdSetButton(&keyboard, SWKBD_BUTTON_RIGHT, "Rename", true);
        if (swkbdInputText(&keyboard, name, sizeof(name)) != SWKBD_BUTTON_RIGHT ||
            name[0] == '\0' || std::strchr(name, '/') || std::strchr(name, '\\'))
        {
            SetStatus("Rename cancelled or invalid");
            return;
        }
        const char* oldExtension = std::strrchr(noteEntries[noteSelected].name, '.');
        const char* newExtension = std::strrchr(name, '.');
        if (!oldExtension || !newExtension || std::strcmp(oldExtension, newExtension) != 0)
        {
            SetStatus("Keep the original note file extension");
            return;
        }
        char oldPath[192] = {};
        char newPath[192] = {};
        BuildChildPath(oldPath, sizeof(oldPath), "sdmc:/3ds/3DSML/notes",
            noteEntries[noteSelected].name);
        BuildChildPath(newPath, sizeof(newPath), "sdmc:/3ds/3DSML/notes", name);
        if (std::strcmp(oldPath, newPath) == 0)
        {
            SetStatus("Filename unchanged");
            return;
        }
        struct stat destinationInfo = {};
        if (stat(newPath, &destinationInfo) == 0)
        {
            SetStatus("A note with that name already exists");
            return;
        }
        if (std::rename(oldPath, newPath) != 0)
            SetStatus("Could not rename note");
        else
        {
            SetStatus("Note renamed");
            LoadNotes();
        }
    }

    void DeleteNote()
    {
        if (noteSelected >= noteEntryCount)
            return;
        char path[192] = {};
        BuildChildPath(path, sizeof(path), "sdmc:/3ds/3DSML/notes",
            noteEntries[noteSelected].name);
        if (std::remove(path) != 0)
            SetStatus("Could not delete note");
        else
        {
            SetStatus("Note deleted");
            LoadNotes();
        }
    }

    void ExecuteNoteAction()
    {
        if (noteSelected >= noteEntryCount)
        {
            actionMenu = ActionMenu::None;
            return;
        }
        if (actionSelection == 0)
            OpenSelectedNote();
        else if (actionSelection == 1)
        {
            OpenSelectedNote();
            if (!noteDrawing)
                EditSelectedNote();
        }
        else if (actionSelection == 2)
            RenameNote();
        else if (actionSelection == 3)
        {
            if (!actionConfirm)
            {
                actionConfirm = true;
                SetStatus("Press A again to delete this note");
                return;
            }
            DeleteNote();
        }
        actionMenu = ActionMenu::None;
        actionConfirm = false;
    }

    void RenameCia()
    {
        if (selectedEntry >= entryCount || entries[selectedEntry].directory)
            return;
        char name[sizeof(entries[selectedEntry].name)] = {};
        std::snprintf(name, sizeof(name), "%s", entries[selectedEntry].name);
        SwkbdState keyboard = {};
        swkbdInit(&keyboard, SWKBD_TYPE_NORMAL, 2, -1);
        swkbdSetHintText(&keyboard, "New CIA filename");
        swkbdSetInitialText(&keyboard, name);
        swkbdSetButton(&keyboard, SWKBD_BUTTON_LEFT, "Cancel", false);
        swkbdSetButton(&keyboard, SWKBD_BUTTON_RIGHT, "Rename", true);
        if (swkbdInputText(&keyboard, name, sizeof(name)) != SWKBD_BUTTON_RIGHT ||
            name[0] == '\0' || !IsCia(name) || std::strchr(name, '/') || std::strchr(name, '\\'))
        {
            SetStatus("Use a valid .cia filename");
            return;
        }
        char oldPath[192] = {};
        char newPath[192] = {};
        BuildChildPath(oldPath, sizeof(oldPath), currentPath, entries[selectedEntry].name);
        BuildChildPath(newPath, sizeof(newPath), currentPath, name);
        if (std::strcmp(oldPath, newPath) == 0)
        {
            SetStatus("Filename unchanged");
            return;
        }
        struct stat destinationInfo = {};
        if (stat(newPath, &destinationInfo) == 0)
        {
            SetStatus("A file with that name already exists");
            return;
        }
        if (std::rename(oldPath, newPath) != 0)
            SetStatus("Could not rename CIA");
        else
        {
            SetStatus("CIA renamed");
            LoadDirectory(currentPath);
        }
    }

    void RenameFile()
    {
        if (selectedEntry >= entryCount || entries[selectedEntry].directory)
            return;
        char name[sizeof(entries[selectedEntry].name)] = {};
        std::snprintf(name, sizeof(name), "%s", entries[selectedEntry].name);
        SwkbdState keyboard = {};
        swkbdInit(&keyboard, SWKBD_TYPE_NORMAL, 2, -1);
        swkbdSetHintText(&keyboard, "New filename");
        swkbdSetInitialText(&keyboard, name);
        swkbdSetButton(&keyboard, SWKBD_BUTTON_LEFT, "Cancel", false);
        swkbdSetButton(&keyboard, SWKBD_BUTTON_RIGHT, "Rename", true);
        if (swkbdInputText(&keyboard, name, sizeof(name)) != SWKBD_BUTTON_RIGHT ||
            name[0] == '\0' || std::strchr(name, '/') || std::strchr(name, '\\'))
        {
            SetStatus("Rename cancelled or invalid");
            return;
        }
        char oldPath[192] = {}, newPath[192] = {};
        BuildChildPath(oldPath, sizeof(oldPath), currentPath, entries[selectedEntry].name);
        BuildChildPath(newPath, sizeof(newPath), currentPath, name);
        if (std::strcmp(oldPath, newPath) == 0)
        {
            SetStatus("Filename unchanged");
            return;
        }
        struct stat destinationInfo = {};
        if (stat(newPath, &destinationInfo) == 0)
        {
            SetStatus("A file with that name already exists");
            return;
        }
        if (std::rename(oldPath, newPath) != 0)
            SetStatus("Could not rename file");
        else
        {
            SetStatus("File renamed");
            LoadDirectory(currentPath);
        }
    }

    void DeleteFile()
    {
        if (selectedEntry >= entryCount || entries[selectedEntry].directory)
            return;
        char path[192] = {};
        BuildChildPath(path, sizeof(path), currentPath, entries[selectedEntry].name);
        if (std::remove(path) != 0)
            SetStatus("Could not delete file");
        else
        {
            SetStatus("File deleted");
            LoadDirectory(currentPath);
        }
    }

    void DeleteCia()
    {
        if (selectedEntry >= entryCount || entries[selectedEntry].directory)
            return;
        char path[192] = {};
        BuildChildPath(path, sizeof(path), currentPath, entries[selectedEntry].name);
        if (std::remove(path) != 0)
            SetStatus("Could not delete CIA");
        else
        {
            SetStatus("CIA deleted");
            LoadDirectory(currentPath);
        }
    }

    void OpenCiaMenu()
    {
        if (selectedEntry >= entryCount || entries[selectedEntry].directory)
            return;
        actionMenu = IsCia(entries[selectedEntry].name) ?
            ActionMenu::Cia : ActionMenu::File;
        actionSelection = 0;
        actionConfirm = false;
    }

    void ExecuteCiaAction()
    {
        if (selectedEntry >= entryCount || !IsCia(entries[selectedEntry].name))
        {
            actionMenu = ActionMenu::None;
            SetStatus("Selected file is not a CIA");
            return;
        }
        char path[192] = {};
        BuildChildPath(path, sizeof(path), currentPath, entries[selectedEntry].name);
        if (actionSelection == 0)
            QueueSelected();
        else if (actionSelection == 1)
            InstallCia(path);
        else if (actionSelection == 2)
        {
            if (InstallCia(path) && std::remove(path) == 0)
                SetStatus("CIA installed and deleted");
            else if (std::strcmp(statusMessage, "CIA installed successfully") == 0)
                SetStatus("Installed, but could not delete CIA");
        }
        else if (actionSelection == 3)
            RenameCia();
        else if (actionSelection == 4)
        {
            if (!actionConfirm)
            {
                actionConfirm = true;
                SetStatus("Press A again to delete this CIA");
                return;
            }
            DeleteCia();
        }
        else if (actionSelection == 5)
            SendNearbyCia();
        actionMenu = ActionMenu::None;
        actionConfirm = false;
    }

    bool IsBodyLZ(const char* name)
    {
        return name && (std::strcmp(name, "body_LZ.bin") == 0 ||
            std::strcmp(name, "BODY_LZ.BIN") == 0);
    }

    void ConvertSelectedThemeBody()
    {
        char sourcePath[224] = {};
        BuildChildPath(sourcePath, sizeof(sourcePath), currentPath, entries[selectedEntry].name);
        mkdir("sdmc:/3ds", 0777);
        mkdir("sdmc:/3ds/3DSML", 0777);
        mkdir("sdmc:/3ds/3DSML/themes", 0777);

        char outputDirectory[224] = {};
        bool foundSlot = false;
        for (unsigned index = 1; index <= 99; ++index)
        {
            std::snprintf(outputDirectory, sizeof(outputDirectory),
                "sdmc:/3ds/3DSML/themes/Imported Theme %u", index);
            struct stat info = {};
            if (stat(outputDirectory, &info) != 0)
            {
                foundSlot = true;
                break;
            }
        }
        if (!foundSlot)
        {
            SetStatus("Theme storage is full");
            return;
        }

        ThemeAssets::ConvertedInfo converted = {};
        char error[96] = {};
        if (!ThemeAssets::ConvertBodyLZ(sourcePath, outputDirectory,
            &converted, error, sizeof(error)))
        {
            std::snprintf(statusMessage, sizeof(statusMessage), "Theme conversion: %.44s", error);
            return;
        }
        std::snprintf(statusMessage, sizeof(statusMessage),
            "Converted background%s%s",
            converted.hasTop ? " top" : "",
            converted.hasBottom ? " bottom" : "");
    }

    void ExecuteFileAction()
    {
        if (selectedEntry >= entryCount || entries[selectedEntry].directory)
        {
            actionMenu = ActionMenu::None;
            return;
        }
        if (IsBodyLZ(entries[selectedEntry].name))
        {
            if (actionSelection == 0)
                ConvertSelectedThemeBody();
            else if (actionSelection == 1)
                RenameFile();
            else if (actionSelection == 2)
            {
                if (!actionConfirm)
                {
                    actionConfirm = true;
                    SetStatus("Press A again to delete this file");
                    return;
                }
                DeleteFile();
            }
        }
        else if (actionSelection == 0)
            RenameFile();
        else if (actionSelection == 1)
        {
            if (!actionConfirm)
            {
                actionConfirm = true;
                SetStatus("Press A again to delete this file");
                return;
            }
            DeleteFile();
        }
        actionMenu = ActionMenu::None;
        actionConfirm = false;
    }

    void ExecuteTitleAction()
    {
        if (selectedTitle >= installedTitleCount)
        {
            actionMenu = ActionMenu::None;
            return;
        }
        if (actionSelection == 0)
        {
            titleDetails = true;
            actionMenu = ActionMenu::None;
            return;
        }
        if (!actionConfirm)
        {
            actionConfirm = true;
            SetStatus("Press A again to delete this title");
            return;
        }
        const Result result = AM_DeleteUserTitle(MEDIATYPE_SD,
            installedTitles[selectedTitle].titleId);
        if (R_SUCCEEDED(result))
        {
            SetStatus("Title deleted");
            titlesLoaded = false;
            titleDetails = false;
            LoadInstalledTitles();
        }
        else
        {
            std::snprintf(statusMessage, sizeof(statusMessage),
                "Title delete failed: 0x%08lX", static_cast<unsigned long>(result));
        }
        actionMenu = ActionMenu::None;
        actionConfirm = false;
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
        // Directory listings can now be large; use O(n log n) sorting rather
        // than the old insertion sort, which became unusably slow on big SD folders.
        if (entries && entryCount > 1)
            std::sort(entries, entries + entryCount, ComesBefore);
    }

    void LoadDirectory(const char* path)
    {
        entryCount = 0;
        selectedEntry = 0;
        entryScroll = 0;
        DIR* directory = opendir(path);
        if (directory)
        {
            while (true)
            {
                dirent* item = readdir(directory);
                if (!item)
                    break;
                if (item->d_name[0] == '.')
                    continue;
                const u32 configuredLimit = Settings::Current().yacmListingLimit;
                if (configuredLimit && entryCount >= static_cast<int>(configuredLimit))
                {
                    SetStatus("YACM listing limit reached; raise it in Settings");
                    break;
                }
                if (entryCount >= entryCapacity)
                {
                    const int nextCapacity = entryCapacity < 64 ? 64 : entryCapacity * 2;
                    Entry* expanded = static_cast<Entry*>(std::realloc(entries,
                        static_cast<size_t>(nextCapacity) * sizeof(Entry)));
                    if (!expanded)
                    {
                        SetStatus("Not enough memory to list this folder");
                        break;
                    }
                    entries = expanded;
                    entryCapacity = nextCapacity;
                }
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
            OpenCiaMenu();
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

    void DrawBrowser(const char* path)
    {
        const UI::Palette& colors = UI::Colors();
        char displayPath[40] = {};
        const size_t pathLength = std::strlen(path);
        if (pathLength > 35)
            std::snprintf(displayPath, sizeof(displayPath), "...%s", path + pathLength - 32);
        else
            std::snprintf(displayPath, sizeof(displayPath), "%s", path);
        UI::DrawText("File browser", 16, 17, 0.58f, colors.ink);
        UI::DrawText(displayPath, 16, 48, 0.36f, colors.accentDark);
        UI::DrawText(ciaOnly ? "CIA only" : "All files", 224, 48, 0.34f, colors.muted);
        for (int i = entryScroll; i < entryCount && i < entryScroll + 10; ++i)
        {
            const float y = 70.0f + (i - entryScroll) * 14.0f;
            if (i == selectedEntry)
                UI::FillRect(14, y - 2, 292, 15, colors.accent);
            char size[20] = {};
            char displayName[40] = {};
            FormatSize(entries[i].size, size, sizeof(size));
            std::snprintf(displayName, sizeof(displayName), "%.34s", entries[i].name);
            UI::DrawText(entries[i].directory ? ">" : " ", 18, y - 1, 0.38f,
                i == selectedEntry ? colors.panel : colors.muted);
            UI::DrawText(displayName, 30, y - 1, 0.38f,
                i == selectedEntry ? colors.panel : colors.ink);
            if (!entries[i].directory)
                UI::DrawText(size, 246, y - 1, 0.34f,
                    i == selectedEntry ? colors.panel : colors.muted);
        }
        if (entryCount > 10)
        {
            UI::FillRect(309, 70, 3, 140, colors.line);
            const int thumbHeight = entryCount > 140 ? 12 : 1400 / entryCount;
            const int scrollRange = entryCount - 10;
            const int thumbY = 70 + (scrollRange > 0 ?
                (140 - thumbHeight) * entryScroll / scrollRange : 0);
            UI::FillRect(309, static_cast<float>(thumbY), 3,
                static_cast<float>(thumbHeight), colors.accent);
        }
        if (entryCount == 0)
            UI::DrawText(ciaOnly ? "No CIA files here" : "No readable entries", 22, 78,
                0.46f, colors.muted);
        if (actionMenu == ActionMenu::None)
            UI::DrawText("A Actions  B Back  X Refresh  Y CIA", 16, 219, 0.36f, colors.muted);
    }

    void DrawStorage()
    {
        const UI::Palette& colors = UI::Colors();
        struct statvfs info = {};
        if (statvfs("sdmc:/", &info) != 0)
        {
            UI::DrawText("Storage information unavailable", 20, 58, 0.48f, colors.muted);
            return;
        }
        const u64 total = static_cast<u64>(info.f_blocks) * info.f_frsize;
        const u64 free = static_cast<u64>(info.f_bfree) * info.f_frsize;
        char totalText[24] = {};
        char freeText[24] = {};
        FormatSize(total, totalText, sizeof(totalText));
        FormatSize(free, freeText, sizeof(freeText));
        UI::DrawText("SD storage", 20, 18, 0.58f, colors.ink);
        UI::DrawText("Total", 20, 55, 0.42f, colors.muted);
        UI::DrawText(totalText, 170, 55, 0.52f, colors.ink);
        UI::DrawText("Free", 20, 83, 0.42f, colors.muted);
        UI::DrawText(freeText, 170, 83, 0.52f, colors.ink);
        UI::DrawText("This view reads metadata only; no scan is cached.", 20, 115,
            0.38f, colors.muted);
    }

    const char* TitleCategoryName(u64 titleId)
    {
        switch (static_cast<u32>(titleId >> 32))
        {
            case 0x00040000: return "Application";
            case 0x0004000E: return "Update data";
            case 0x0004008C: return "DLC / add-on";
            case 0x00040010: return "System app";
            case 0x00040130: return "System module";
            case 0x00040138: return "Firmware";
            default: return "Other title";
        }
    }

    const char* TitleDisplayName(const InstalledTitle& title)
    {
        const char* name = TitleDatabase::FindTitleName(title.titleId);
        return name ? name : TitleCategoryName(title.titleId);
    }

    void DrawTitles()
    {
        const UI::Palette& colors = UI::Colors();
        if (titleDetails && selectedTitle < installedTitleCount)
        {
            const InstalledTitle& title = installedTitles[selectedTitle];
            char id[24] = {};
            char size[24] = {};
            char version[16] = {};
            std::snprintf(id, sizeof(id), "%016llX",
                static_cast<unsigned long long>(title.titleId));
            FormatSize(title.size, size, sizeof(size));
            std::snprintf(version, sizeof(version), "%u", title.version);
            UI::DrawText("Title details", 16, 18, 0.60f, colors.ink);
            char displayName[48] = {};
            std::snprintf(displayName, sizeof(displayName), "%.46s", TitleDisplayName(title));
            UI::DrawText(displayName, 18, 49, 0.45f, colors.accentDark);
            UI::DrawText("Product code", 18, 72, 0.38f, colors.muted);
            UI::DrawText(title.productCode, 130, 72, 0.38f, colors.ink);
            UI::DrawText("Category", 18, 94, 0.38f, colors.muted);
            UI::DrawText(TitleCategoryName(title.titleId), 130, 94, 0.38f, colors.ink);
            UI::DrawText("Title ID", 18, 118, 0.40f, colors.muted);
            UI::DrawText(id, 18, 137, 0.42f, colors.ink);
            UI::DrawText("Version", 18, 160, 0.40f, colors.muted);
            UI::DrawText(version, 110, 160, 0.42f, colors.ink);
            UI::DrawText("Installed size", 18, 181, 0.40f, colors.muted);
            UI::DrawText(size, 130, 181, 0.42f, colors.ink);
            UI::DrawText("B back", 16, 224, 0.34f, colors.accentDark);
            return;
        }
        char titleHeading[48] = {};
        std::snprintf(titleHeading, sizeof(titleHeading), "Installed titles (%d)", installedTitleCount);
        UI::DrawText(titleHeading, 16, 18, 0.48f, colors.ink);
        UI::DrawText(hideNumericTitles ? "Numeric IDs hidden" : "All titles shown",
            176, 18, 0.36f, colors.muted);
        for (int i = titleScroll; i < installedTitleCount && i < titleScroll + 10; ++i)
        {
            const float rowTop = 43.0f + (i - titleScroll) * 16.0f;
            const float textY = rowTop + 2.0f;
            const InstalledTitle& title = installedTitles[i];
            if (i == selectedTitle)
                UI::DrawSelection(8, rowTop, 304, 15);

            // A compact, deterministic placeholder tile is shown until the
            // title's encrypted SMDH artwork can be read through AM/FS.
            const u32 tint = C2D_Color32(
                70 + static_cast<u8>((title.titleId >> 8) & 0x5F),
                90 + static_cast<u8>((title.titleId >> 16) & 0x5F),
                115 + static_cast<u8>((title.titleId >> 24) & 0x5F), 255);
            UI::FillRect(12, rowTop + 1, 12, 12, tint);
            UI::DrawCenteredText("?", 18, rowTop + 1, 0.34f, colors.panel);

            char titleLabel[40] = {};
            std::snprintf(titleLabel, sizeof(titleLabel), "%.38s", TitleDisplayName(title));
            char version[24] = {};
            std::snprintf(version, sizeof(version), "v%u", title.version);
            UI::DrawText(titleLabel, 31, textY, 0.38f,
                i == selectedTitle ? colors.panel : colors.ink);
            UI::DrawText(version, 266, textY, 0.32f,
                i == selectedTitle ? colors.panel : colors.muted);
        }
        if (installedTitleCount == 0)
            UI::DrawText(hideNumericTitles ? "No named titles found" :
                "No installed titles found", 20, 80, 0.44f, colors.muted);
        UI::DrawText("A details   Y numeric filter   X refresh", 14, 219, 0.34f,
            colors.muted);
    }

    void DrawTransfer()
    {
        const UI::Palette& colors = UI::Colors();
        UI::DrawText("Nearby transfer", 16, 18, 0.58f, colors.ink);
        UI::DrawText("CIA files can be sent between trusted devices", 16, 49,
            0.38f, colors.muted);
        UI::DrawText("Choose Receive to wait for an incoming CIA.", 16, 75,
            0.38f, colors.ink);
        UI::DrawText("Installed-title metadata is shown in Titles.", 16, 103,
            0.38f, colors.muted);
        UI::DrawText("Full installed-title export requires an AM export API", 16, 131,
            0.34f, colors.muted);
        UI::DrawText("that is not available in this libctru target.", 16, 146,
            0.34f, colors.muted);
        UI::DrawText("A start   B back", 16, 219, 0.38f, colors.accentDark);
    }

    void DrawQrScanner()
    {
        const UI::Palette& colors = UI::Colors();
        UI::DrawText("QR code scanner", 16, 18, 0.58f, colors.ink);
        UI::DrawText(qrStatus, 16, 49, 0.40f, colors.accentDark);
        if (qrHasResult)
        {
            UI::DrawText(qrAwaitingConfirm ? "Review decoded payload:" : "Confirmed payload:", 16, 77, 0.38f, colors.muted);
            const unsigned length = static_cast<unsigned>(std::strlen(qrResult));
            for (unsigned line = 0; line < 5; ++line)
            {
                const unsigned offset = line * 48;
                if (offset >= length) break;
                char chunk[49] = {};
                const unsigned count = length - offset < 48 ? length - offset : 48;
                std::memcpy(chunk, qrResult + offset, count);
                UI::DrawText(chunk, 16, 99 + line * 15, 0.34f, colors.ink);
            }
            if (qrAwaitingConfirm)
                UI::DrawText("A Confirm payload   B Discard", 12, 219, 0.36f, colors.accentDark);
            else
                UI::DrawText("A Scan again", 16, 219, 0.36f, colors.accentDark);
        }
        else
        {
            UI::DrawText("No QR payload scanned yet.", 16, 85, 0.40f, colors.muted);
            UI::DrawText("A Start live camera scan", 16, 219, 0.36f, colors.accentDark);
        }
    }

    void DrawQueue()
    {
        const UI::Palette& colors = UI::Colors();
        UI::DrawText("CIA install queue", 20, 18, 0.58f, colors.ink);
        UI::DrawText(installAllConfirm ? "Press Y again to install all queued CIAs" :
            (installConfirm ? "Press A again to install next CIA" :
            "A Install next   Y Install all   X Clear"), 20, 46, 0.34f, colors.muted);
        for (int i = 0; i < queueCount; ++i)
        {
            const char* slash = std::strrchr(queuedFiles[i], '/');
            UI::DrawText(slash ? slash + 1 : queuedFiles[i], 22, 75 + i * 18,
                0.38f, colors.ink);
        }
        if (queueCount == 0)
            UI::DrawText("Queue is empty", 22, 75, 0.42f, colors.muted);
        UI::DrawText("B Browser   YACM validates each CIA through AM", 20, 219,
            0.34f, colors.accentDark);
    }

    void DrawMusic(const UI::Palette& colors)
    {
        u32 background = colors.background;
        u32 ink = colors.ink;
        u32 muted = colors.muted;
        u32 accent = colors.accentDark;
        if (musicTheme == 1)
        {
            background = C2D_Color32(13, 22, 39, 255);
            ink = C2D_Color32(235, 242, 255, 255);
            muted = C2D_Color32(150, 175, 205, 255);
            accent = C2D_Color32(100, 190, 255, 255);
        }
        else if (musicTheme == 2)
        {
            background = C2D_Color32(232, 235, 240, 255);
            ink = C2D_Color32(28, 32, 39, 255);
            muted = C2D_Color32(105, 112, 123, 255);
            accent = C2D_Color32(45, 115, 205, 255);
        }
        else if (musicTheme == 3)
        {
            background = C2D_Color32(42, 28, 20, 255);
            ink = C2D_Color32(255, 237, 205, 255);
            muted = C2D_Color32(190, 158, 119, 255);
            accent = C2D_Color32(255, 169, 73, 255);
        }
        else if (musicTheme == 4)
        {
            background = C2D_Color32(20, 43, 68, 255);
            ink = C2D_Color32(240, 248, 255, 255);
            muted = C2D_Color32(145, 185, 210, 255);
            accent = C2D_Color32(75, 205, 225, 255);
        }
        UI::FillRect(0, 0, 320, 240, background);
        const char* skinName = musicTheme == 0 ? "Default" :
            (musicTheme == 1 ? "PSP" : (musicTheme == 2 ? "iPod" :
            (musicTheme == 3 ? "Cassette" : "DS")));
        char heading[48] = {};
        std::snprintf(heading, sizeof(heading), "Music / %s", skinName);
        UI::DrawText(heading, 18, 16, 0.78f, ink);
        UI::DrawText("SD:/3ds/3DSML/music and subfolders", 18, 45, 0.48f, accent);
        if (!musicLoaded)
        {
            UI::FillRect(18, 88, 284, 12, colors.line);
            const float pulse = static_cast<float>((musicScanVisited % 8) + 1) / 8.0f;
            UI::FillRect(18, 88, 284.0f * pulse, 12, accent);
            char found[64] = {};
            std::snprintf(found, sizeof(found), "Found %d tracks", musicEntryCount);
            UI::DrawText("Scanning for music...", 20, 113, 0.62f, ink);
            UI::DrawText(found, 20, 145, 0.44f, muted);
            UI::DrawText("Checking music folders on the SD card", 20, 169, 0.34f, muted);
            UI::DrawText("B  Back to launcher", 20, 211, 0.40f, accent);
            return;
        }
        UI::DrawText("A Play  Y Queue  X Favorite  L Pause", 8, 211, 0.40f, muted);
        UI::DrawText("R Shuffle  SELECT Repeat  START Queue", 8, 226, 0.40f, muted);
        if (musicQueueOpen)
        {
            UI::FillRect(10, 65, 300, 132, colors.line);
            UI::FillRect(12, 67, 296, 128, colors.panel);
            UI::DrawText(musicRecentOpen ? "Recent: A play, X remove, Y export, R queue" :
                "Queue: A play, X remove, Y export, R recent", 18, 72, 0.30f, ink);
            const int visibleCount = musicRecentOpen ? musicRecentCount : musicQueueCount;
            for (int q = 0; q < visibleCount && q < 7; ++q)
            {
                const char* path = musicRecentOpen ? musicRecent[q] : musicQueue[q];
                const char* slash = std::strrchr(path, '/');
                UI::DrawText(slash ? slash + 1 : path, 22, 96 + q * 13,
                    0.39f, q == musicQueueSelected ? accent : ink);
            }
            if (!visibleCount) UI::DrawText(musicRecentOpen ? "No recent tracks" : "Queue is empty",
                22, 110, 0.38f, muted);
            return;
        }
        constexpr float listTop = 66.0f;
        constexpr float rowHeight = 15.0f;
        musicScrollPosition += (static_cast<float>(musicScroll) - musicScrollPosition) * 0.28f;
        if (std::fabs(static_cast<float>(musicScroll) - musicScrollPosition) < 0.025f)
            musicScrollPosition = static_cast<float>(musicScroll);
        const int firstRow = static_cast<int>(musicScrollPosition);
        ++musicMarqueeTick;
        for (int i = firstRow; i < musicEntryCount && i < firstRow + 7; ++i)
        {
            const float y = listTop + (static_cast<float>(i) - musicScrollPosition) * rowHeight;
            if (i == musicSelected)
                UI::DrawSelection(12, y, 296, rowHeight);
            const bool favorite = MusicIsFavorite(musicEntries[i].path);
            const char* name = musicEntries[i].name;
            char row[48] = {};
            unsigned prefix = favorite ? 2u : 0u;
            if (i == musicSelected && std::strlen(name) > 29)
            {
                constexpr unsigned visible = 29;
                const unsigned length = static_cast<unsigned>(std::strlen(name));
                const unsigned cycle = length + 5;
                const unsigned start = (musicMarqueeTick / 7) % cycle;
                if (favorite) { row[0] = '*'; row[1] = ' '; }
                for (unsigned n = 0; n < visible; ++n)
                {
                    const unsigned at = (start + n) % cycle;
                    row[prefix + n] = at < length ? name[at] : ' ';
                }
                row[prefix + visible] = 0;
            }
            else
                std::snprintf(row, sizeof(row), "%s%.43s", favorite ? "* " : "", name);
            UI::DrawCenteredText(row, 160, y + 1.5f, 0.49f,
                i == musicSelected ? colors.panel : ink);
        }
        if (musicEntryCount == 0)
        {
            UI::DrawText("No supported audio files found.", 20, 92, 0.46f, muted);
            UI::DrawText("WAV, BCSTM, and optional OGG/MP3 are supported.", 20, 116,
                0.36f, muted);
        }
        UI::DrawText(musicMessage, 20, 174, 0.39f, muted);
        char mode[64] = {};
        std::snprintf(mode, sizeof(mode), "%s | Repeat %s | Vol %d%%",
            musicShuffle ? "Shuffle" : "In order",
            musicRepeatMode == 0 ? "Off" : (musicRepeatMode == 1 ? "All" : "One"),
            musicVolume * 10);
        UI::DrawText(mode, 20, 190, 0.36f, accent);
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
                for (int i = 1; i < drawingPointCount; ++i)
                {
                    if (IsStrokeBreak(drawingPoints[i]) || IsStrokeBreak(drawingPoints[i - 1]))
                        continue;
                    UI::DrawLine(drawingPoints[i - 1].x, drawingPoints[i - 1].y,
                        drawingPoints[i].x, drawingPoints[i].y, 2.8f, colors.accent);
                }
                UI::DrawText("Touch to draw   X Clear   B Save", 16, 219, 0.36f,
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
        // Use one consistent row height for the background, label, and
        // touch hitbox. The selection is a single filled rectangle; no
        // separate underline or bottom rule is drawn.
        constexpr float noteListTop = 76.0f;
        constexpr float noteRowHeight = 16.0f;
        for (int i = noteScroll; i < noteEntryCount && i < noteScroll + 8; ++i)
        {
            const float rowTop = noteListTop + (i - noteScroll) * noteRowHeight;
            if (i == noteSelected)
                UI::DrawSelection(14, rowTop, 292, noteRowHeight);
            UI::DrawText(noteEntries[i].name, 22, rowTop + 3.0f, 0.44f,
                i == noteSelected ? colors.panel : colors.ink);
        }
        if (noteEntryCount == 0)
            UI::DrawText("No notes yet. Press X to create one.", 20, 90, 0.46f, colors.muted);
        UI::DrawText("A Actions   X Text   Y Draw   B Back", 16, 219, 0.34f, colors.muted);
    }

    void DrawActionMenu(const UI::Palette& colors)
    {
        const char* ciaActions[6] = { "Add to queue", "Install", "Install and delete",
            "Rename", "Delete", "Send nearby" };
        const char* fileActions[3] = { "Convert theme body", "Rename", "Delete" };
        const char* regularFileActions[2] = { "Rename", "Delete" };
        const char* noteActions[4] = { "Open", "Edit", "Rename", "Delete" };
        const char* titleActions[2] = { "Details", "Delete title" };
        const bool themeBody = actionMenu == ActionMenu::File &&
            selectedEntry < entryCount && IsBodyLZ(entries[selectedEntry].name);
        const int count = actionMenu == ActionMenu::Cia ? 6 :
            actionMenu == ActionMenu::Title ? 2 :
            actionMenu == ActionMenu::File ? (themeBody ? 3 : 2) : 4;
        const char** labels = actionMenu == ActionMenu::Cia ? ciaActions :
            actionMenu == ActionMenu::Title ? titleActions :
            actionMenu == ActionMenu::File ? (themeBody ? fileActions : regularFileActions) : noteActions;
        const bool fileSheet = actionMenu == ActionMenu::Cia || actionMenu == ActionMenu::File;
        const float panelHeight = actionMenu == ActionMenu::Cia ? 194.0f :
            actionMenu == ActionMenu::File ? 132.0f :
            actionMenu == ActionMenu::Title ? 116.0f : 184.0f;
        UI::FillRect(8, 34, 304, panelHeight, colors.panel);
        UI::FillRect(8, 34, 304, 2, colors.accent);
        UI::DrawText(actionMenu == ActionMenu::Cia ? "CIA actions" :
            actionMenu == ActionMenu::File ? "File actions" :
            actionMenu == ActionMenu::Title ? "Title actions" : "Note actions",
            20, 43, 0.58f, colors.ink);
        float firstY = 78.0f;
        if (fileSheet && selectedEntry < entryCount)
        {
            UI::DrawText(entries[selectedEntry].name, 20, 64, 0.34f, colors.muted);
            firstY = 91.0f;
        }
        for (int i = 0; i < count; ++i)
        {
            const float y = firstY + i * (actionMenu == ActionMenu::Cia ? 20.0f : 25.0f);
            if (i == actionSelection)
                UI::DrawSelection(16, y - 3, 288, 21);
            UI::DrawText(labels[i], 28, y, 0.43f,
                i == actionSelection ? colors.panel : colors.ink);
        }
        const float hintY = fileSheet ? 226.0f :
            actionMenu == ActionMenu::Title ? 128.0f : 207.0f;
        UI::DrawText(actionConfirm ? "A confirm delete   B cancel" : "A choose   B cancel",
            18, hintY, 0.36f, colors.accentDark);
    }

    void DrawPower(const UI::Palette& colors)
    {
        const char* actions[4] = { "Power off", "Restart", "HB Launcher", "Back" };
        UI::DrawText("Power menu", 18, 18, 0.70f, colors.ink);
        for (int i = 0; i < 4; ++i)
        {
            const float y = 78.0f + i * 23.0f;
            if (i == powerSelected)
                UI::DrawSelection(16, y - 3, 288, 21);
            UI::DrawText(actions[i], 28, y, 0.48f,
                i == powerSelected ? colors.panel : colors.ink);
        }
        UI::DrawText(powerMessage, 18, 219, 0.36f, colors.accentDark);
    }

    void DrawSettings(const UI::Palette& colors)
    {
        if (themeManagerOpen)
        {
            UI::DrawText("Imported themes", 18, 18, 0.72f, colors.ink);
            const char* targetName = themeAssignTarget == 8 ? "Global" :
                Launcher::Name(static_cast<Launcher::App>(themeAssignTarget));
            char targetLabel[64] = {};
            std::snprintf(targetLabel, sizeof(targetLabel), "Assignment target: %.32s", targetName);
            UI::DrawText(targetLabel, 18, 43, 0.35f, colors.muted);
            if (!importedThemeCount) UI::DrawCenteredText("No imported themes yet", 160, 105, 0.48f, colors.muted);
            for (int row = 0; row < 7; ++row)
            {
                const int index = importedThemeScroll + row;
                if (index >= importedThemeCount) break;
                const float y = 67.0f + row * 17.0f;
                if (index == importedThemeSelected) UI::DrawSelection(12, y - 2, 140, 16);
                char shortName[24] = {};
                std::snprintf(shortName, sizeof(shortName), "%.21s", importedThemeNames[index]);
                UI::DrawText(shortName, 18, y, 0.36f,
                    index == importedThemeSelected ? colors.panel : colors.ink);
            }
            UI::DrawText("Artwork preview", 164, 55, 0.34f, colors.muted);
            if (importedThemeSelected < importedThemeCount)
                UI::DrawImportedThemePreview(importedThemeNames[importedThemeSelected],
                    164, 72, 140, 84);
            UI::DrawButton("APPLY", 12, 192, 66, importedThemeCount > 0);
            UI::DrawButton("IMPORT QR", 82, 192, 88, false);
            UI::DrawButton(themeDeleteConfirm ? "CONFIRM" : "DELETE", 174, 192, 72, importedThemeCount > 0);
            UI::DrawButton("BACK", 250, 192, 58, false);
            if (themeDeleteConfirm) UI::DrawText("Tap DELETE again to confirm", 14, 218, 0.31f, colors.accentDark);
            else UI::DrawText("Tap target name above to change assignment", 14, 218, 0.31f, colors.muted);
            return;
        }
        UI::DrawButton("GENERAL", 8, 16, 72, settingsSection == 0);
        UI::DrawButton("THEMES", 84, 16, 72, settingsSection == 1);
        UI::DrawButton("CONSOLE", 160, 16, 72, settingsSection == 2);
        UI::DrawButton("APPS", 236, 16, 72, settingsSection == 3);
        UI::FillRect(8, 44, 300, 1, colors.line);
        if (settingsSection == 0)
        {
            UI::DrawText("Animations", 18, 79, 0.40f, colors.muted);
            UI::DrawText(Settings::Current().animations ? "On" : "Off", 18, 91, 0.42f, settingsItem == 0 ? colors.accentDark : colors.ink);
            UI::DrawText("Auto update check", 18, 103, 0.40f, colors.muted);
            UI::DrawText(Settings::Current().autoCheckUpdates ? "On" : "Off", 18, 115, 0.42f, settingsItem == 1 ? colors.accentDark : colors.ink);
            UI::DrawText("Debug mode", 18, 127, 0.40f, colors.muted);
            UI::DrawText(Settings::Current().extensiveErrors ? "On" : "Off", 18, 139, 0.42f, settingsItem == 2 ? colors.accentDark : colors.ink);
            UI::DrawText("Store download limit", 18, 151, 0.39f, colors.muted);
            const bool unlimited = Settings::Current().storeDownloadLimitMiB == 0;
            UI::FillRect(18, 164, 154, 21, unlimited ? colors.line : colors.panel);
            char limitText[32] = {};
            if (unlimited) std::snprintf(limitText, sizeof(limitText), "Disabled");
            else std::snprintf(limitText, sizeof(limitText), "%lu MiB", static_cast<unsigned long>(Settings::Current().storeDownloadLimitMiB));
            UI::DrawText(limitText, 25, 170, 0.40f, unlimited ? colors.muted : (settingsItem == 3 ? colors.accentDark : colors.ink));
            UI::DrawButton(unlimited ? "NO LIMIT: ON" : "NO LIMIT: OFF", 180, 164, 128, settingsItem == 4);
            UI::DrawText("YACM listing limit", 18, 187, 0.39f, colors.muted);
            const bool yacmUnlimited = Settings::Current().yacmListingLimit == 0;
            char yacmLimitText[32] = {};
            if (yacmUnlimited) std::snprintf(yacmLimitText, sizeof(yacmLimitText), "Unlimited");
            else std::snprintf(yacmLimitText, sizeof(yacmLimitText), "%lu entries",
                static_cast<unsigned long>(Settings::Current().yacmListingLimit));
            UI::DrawText(yacmLimitText, 18, 201, 0.37f,
                settingsItem == 5 ? colors.accentDark : colors.ink);
            UI::DrawButton(yacmUnlimited ? "NO LIMIT: ON" : "NO LIMIT: OFF",
                180, 190, 128, settingsItem == 6);
            UI::DrawButton(settingsResetConfirm ? "CONFIRM RESET" : "RESET TO DEFAULTS",
                18, 222, 150, settingsItem == 7);
        }
        else if (settingsSection == 1)
        {
            UI::DrawText("Color preset", 18, 57, 0.46f, colors.muted);
            if (settingsItem == 0) UI::DrawSelection(14, 69, 220, 21);
            UI::DrawText(Settings::ThemeName(), 18, 74, 0.46f,
                settingsItem == 0 ? colors.panel : colors.ink);
            UI::DrawText("UP/DOWN Focus  LEFT/RIGHT Change", 18, 96, 0.34f, colors.accentDark);
            UI::DrawButton("IMPORTED", 212, 92, 96, false);
            UI::DrawText("Launcher layout", 18, 119, 0.42f, colors.muted);
            UI::DrawButton("REGULAR", 18, 137, 88, Settings::Current().layout == Settings::Layout::Regular);
            UI::DrawButton("LIST", 112, 137, 88, Settings::Current().layout == Settings::Layout::List);
            UI::DrawButton("GRID", 206, 137, 88, Settings::Current().layout == Settings::Layout::Grid);
            if (Settings::Current().layout == Settings::Layout::Grid)
            {
                UI::DrawText("Grid icon rows", 18, 171, 0.42f, colors.muted);
                for (int row = 1; row <= 3; ++row)
                {
                    char label[12] = {};
                    std::snprintf(label, sizeof(label), "%d ROW", row);
                    UI::DrawButton(label, 18 + (row - 1) * 94, 187, 88,
                        Settings::Current().gridRows == row);
                }
            }
            else UI::DrawText("", 18, 184, 0.36f, colors.muted);
            if (Settings::Current().layout == Settings::Layout::Regular)
            {
                UI::DrawText("Regular icon spacing", 18, 198, 0.40f, colors.muted);
                UI::DrawButton("COMPACT", 18, 209, 88, Settings::Current().iconSpacing == 8);
                UI::DrawButton("NORMAL", 112, 209, 88, Settings::Current().iconSpacing == 12);
                UI::DrawButton("WIDE", 206, 209, 88, Settings::Current().iconSpacing == 16);
            }
            else
                UI::DrawText("Icon spacing applies to Regular layout.", 18, 218, 0.32f, colors.muted);
        }
        else if (settingsSection == 2)
        {
            UI::DrawText("Audio method", 18, 62, 0.42f, colors.muted);
            const AudioBackend::Mode mode = AudioBackend::PreferredMode();
            const bool openDspSupported = AudioBackend::OpenDSPSupported();
            const char* modeName = mode == AudioBackend::Mode::OpenDSP ?
                (openDspSupported ? "OpenDSP [RECOMMENDED]" : "OpenDSP [UNAVAILABLE ON O3DS]") :
                mode == AudioBackend::Mode::FirmwareDump ? "DSP dump [ALTERNATIVE]" :
                    "No sound [NOT RECOMMENDED]";
            UI::DrawText(modeName, 18, 82, 0.49f, settingsItem == 0 ? colors.accentDark : colors.ink);
            UI::DrawText("A / LEFT / RIGHT changes the startup audio choice.", 18, 106, 0.42f, colors.muted);
            UI::DrawText("Don't show audio setup at boot", 18, 143, 0.46f, colors.muted);
            UI::DrawText(AudioBackend::DontShowAgain() ? "On" : "Off", 18, 162, 0.50f,
                settingsItem == 1 ? colors.accentDark : colors.ink);
            UI::DrawText(openDspSupported ?
                "OpenDSP is easier to set up and supports built-in MP3/Ogg." :
                "OpenDSP is temporarily disabled on Original 3DS.", 18, 187, 0.36f, colors.muted);
            UI::DrawText("DSP dump is an alternative using dspfirm.cdc.", 18, 203, 0.36f, colors.muted);
            UI::DrawText("A / LEFT / RIGHT  Change   B Back", 18, 223, 0.38f, colors.accentDark);
        }
        else
        {
            UI::DrawText("Module", 18, 53, 0.34f, colors.muted);
            UI::DrawText("Theme assignment", 176, 53, 0.34f, colors.muted);
            for (int i = 0; i < 8; ++i)
            {
                const float y = 72.0f + i * 17.0f;
                if (i == settingsItem)
                    UI::DrawSelection(12, y - 2, 284, 16);
                const char* moduleName = Launcher::Name(static_cast<Launcher::App>(i));
                const u8 assigned = Settings::Current().moduleThemes[i];
                const char* themeName = assigned == 255 ? "Default" :
                    Settings::ThemeLabel(static_cast<Settings::Theme>(assigned));
                UI::DrawText(moduleName, 18, y, 0.46f,
                    i == settingsItem ? colors.panel : colors.ink);
                UI::DrawText(themeName, 184, y, 0.46f,
                    i == settingsItem ? colors.panel : colors.accentDark);
            }
            UI::DrawText("A / LEFT / RIGHT  Change theme", 18, 225, 0.38f, colors.accentDark);
            UI::DrawText("Default follows the global color preset.", 18, 210, 0.34f, colors.muted);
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
            UI::DrawText("Yet Another CIA Manager", 18, 48, 0.58f, colors.ink);
            UI::DrawText(path, 18, 111, 0.42f, colors.accentDark);
            UI::DrawText(statusMessage, 18, 142, 0.50f, colors.ink);
            UI::DrawText("L/R View   B Back", 18, 211, 0.40f, colors.accentDark);
            return;
        }
        if (app == Launcher::App::Music)
        {
            UI::DrawText("Music", 18, 42, 0.78f, colors.ink);
            if (!musicLoaded)
            {
                char progress[64] = {};
                std::snprintf(progress, sizeof(progress), "Scanning... %d tracks found",
                    musicEntryCount);
                UI::DrawText(progress, 18, 86, 0.42f, colors.accentDark);
                UI::DrawText("Please wait while the SD card is checked.", 18, 111,
                    0.38f, colors.muted);
                UI::DrawText("B cancels scanning", 18, 139, 0.38f, colors.muted);
                return;
            }
            if (musicSelected >= 0 && musicSelected < musicEntryCount)
            {
                if (!musicEntries[musicSelected].metadataLoaded)
                    ReadMusicMetadata(musicEntries[musicSelected]);
                const MusicMetadata::Track& meta = musicEntries[musicSelected].metadata;
                auto line = [&](const char* label, const char* value, float y)
                {
                    if (!value || !*value) return;
                    char text[112] = {};
                    std::snprintf(text, sizeof(text), "%s: %.76s", label, value);
                    UI::DrawText(text, 18, y, 0.37f, colors.ink);
                };
                if (meta.title[0])
                {
                    constexpr unsigned titleVisible = 25;
                    const unsigned titleLength = static_cast<unsigned>(std::strlen(meta.title));
                    char titleText[32] = {};
                    if (titleLength > titleVisible)
                    {
                        ++musicTopMarqueeTick;
                        const unsigned cycle = titleLength + 7;
                        const unsigned start = (musicTopMarqueeTick / 6) % cycle;
                        for (unsigned n = 0; n < titleVisible; ++n)
                        {
                            const unsigned at = (start + n) % cycle;
                            titleText[n] = at < titleLength ? meta.title[at] : ' ';
                        }
                    }
                    else
                        std::snprintf(titleText, sizeof(titleText), "%s", meta.title);
                    UI::DrawText(titleText, 18, 64, 0.50f, colors.ink);
                }
                line("Artist", meta.artist, 83);
                line("Album", meta.album, 94);
                line("Album artist", meta.albumArtist, 108);
                line("Genre", meta.genre, 122);
                line("Year", meta.year, 136);
                line("Track", meta.track, 150);
                line("Disc", meta.disc, 164);
                line("Composer", meta.composer, 178);
                line("Comment", meta.comment, 192);
                char tech[64] = {};
                std::snprintf(tech, sizeof(tech), "%s%s%s%s%s",
                    meta.codec, meta.technical[0] ? "  " : "", meta.technical,
                    meta.duration[0] ? "  " : "", meta.duration);
                UI::DrawText(tech, 18, 208, 0.32f, colors.muted);
            }
            else
                UI::DrawText(musicLoaded ? "No supported songs found" : "Library ready to scan",
                    18, 112, 0.42f, colors.muted);
            if (musicLoaded)
                UI::DrawMusicArtwork(musicArtworkRgbPath, 250, 75, 140, 140);
            UI::DrawText(musicMessage, 250, 222, 0.34f, colors.muted);
            return;
        }
        if (app == Launcher::App::Notes)
        {
            UI::DrawText("Notes", 18, 48, 0.86f, colors.ink);
            UI::DrawText(notesLoaded ? "Notes folder scanned" : "Notes folder ready", 18, 116,
                0.45f, colors.accentDark);
            UI::DrawText(noteOpen ? "Editing note" : "A actions  X text  Y drawing", 18, 150,
                0.40f, colors.muted);
            UI::DrawText("B Back", 18, 211, 0.40f, colors.accentDark);
            return;
        }
        if (app == Launcher::App::Power)
        {
            UI::DrawText("Power", 18, 48, 0.86f, colors.ink);
            UI::DrawText("Actions require physical-console validation", 18, 119,
                0.42f, colors.accentDark);
            UI::DrawText("B Back", 18, 211, 0.40f, colors.accentDark);
            return;
        }
        if (app == Launcher::App::Updater)
        {
            UI::DrawText("Updater", 18, 48, 0.86f, colors.ink);
            UI::DrawText("B Back", 18, 211, 0.40f, colors.accentDark);
            return;
        }
        if (app == Launcher::App::Store)
        {
            UI::DrawText("Store", 18, 48, 0.86f, colors.ink);
            UI::DrawText("B Back", 18, 211, 0.40f, colors.accentDark);
            return;
        }
        if (app == Launcher::App::Help)
        {
            UI::DrawText("Help", 18, 48, 0.86f, colors.ink);
            UI::DrawText("B Back", 18, 211, 0.40f, colors.accentDark);
            return;
        }
        UI::DrawText(Launcher::Name(app), 18, 48, 0.86f, colors.ink);
        UI::FillRect(18, 116, 364, 1, colors.line);
        UI::DrawText("3DS Multipurpose Loader", 18, 142, 0.62f, colors.ink);
        UI::DrawText("B Back", 18, 211, 0.40f, colors.accentDark);
    }

    void Draw(Launcher::App app, const char* path)
    {
        const UI::Palette& colors = UI::Colors();
        UI::FillRect(0, 0, 320, 240, colors.background);
        UI::DrawThemeBackground(false);
        if (app == Launcher::App::YACM)
        {
            if (!directoryLoaded)
                LoadDirectory(path);
            if (yacmView == VIEW_START)
            {
                UI::DrawText("YACM", 18, 17, 0.72f, colors.ink);
                const char* choices[7] = { "Browse all files", "CIA installer", "Installed titles",
                    "SD storage", "Install queue", "Nearby transfer", "QR scanner" };
                for (int i = 0; i < 7; ++i)
                {
                    const float y = 69.0f + i * 21.0f;
                    if (i == yacmStartSelection)
                        UI::DrawSelection(14, y - 3, 292, 19);
                    UI::DrawText(choices[i], 24, y, 0.43f,
                        i == yacmStartSelection ? colors.panel : colors.ink);
                }
                UI::DrawText("UP/DOWN Select   A Open   B Back", 14, 224,
                    0.34f, colors.accentDark);
                return;
            }
            if (yacmView == VIEW_BROWSER)
                DrawBrowser(path);
            else if (yacmView == VIEW_TITLES)
                DrawTitles();
            else if (yacmView == VIEW_STORAGE)
                DrawStorage();
            else if (yacmView == VIEW_QUEUE)
                DrawQueue();
            else if (yacmView == VIEW_TRANSFER)
                DrawTransfer();
            else
                DrawQrScanner();
            if (actionMenu == ActionMenu::Cia || actionMenu == ActionMenu::File ||
                actionMenu == ActionMenu::Title)
                DrawActionMenu(colors);
            return;
        }
        if (app == Launcher::App::Settings)
        {
            DrawSettings(colors);
            UI::DrawPopup();
            return;
        }
        if (app == Launcher::App::Updater)
        {
            if (networkRepairOpen)
            {
                DrawNetworkRepair(colors);
                return;
            }
            UI::DrawText("Updater", 18, 12, 0.68f, colors.ink);
            UI::DrawButton("Check for updates", 12, 39, 296, updaterSelection == 0);
            UI::DrawButton("Reinstall current version", 12, 67, 296, updaterSelection == 1);
            char channelLabel[48] = {};
            std::snprintf(channelLabel, sizeof(channelLabel), "Channel: %s",
                Settings::UpdateChannelName());
            UI::DrawButton(channelLabel, 12, 95, 296, updaterSelection == 2);
            UI::DrawButton("Network repair", 12, 123, 296, updaterSelection == 3);
            UI::DrawText(Settings::UpdateMessage(), 18, 160, 0.36f, colors.accentDark);
            UI::DrawText("A Select   X Check 3DSML   B Back", 10, 224, 0.32f, colors.muted);
            if (updatePrompt)
            {
                UI::FillRect(12, 65, 296, 112, colors.line);
                UI::FillRect(14, 67, 292, 108, colors.panel);
                UI::DrawText("3DSML update available", 25, 77, 0.55f, colors.ink);
                UI::DrawText(Settings::UpdateMessage(), 25, 101, 0.34f, colors.muted);
                UI::DrawText("A Update now", 25, 127, 0.42f, colors.accentDark);
                UI::DrawText("B Remind me later", 25, 146, 0.42f, colors.ink);
                UI::DrawText("X Ignore this update", 165, 146, 0.36f, colors.ink);
            }
            if (reinstallPrompt)
            {
                UI::FillRect(18, 70, 284, 94, colors.line);
                UI::FillRect(20, 72, 280, 90, colors.panel);
                UI::DrawText("Reinstall current version?", 32, 82, 0.54f, colors.ink);
                UI::DrawText("Download the newest build for this beta.", 32, 108, 0.34f, colors.muted);
                UI::DrawText("A Reinstall   B Cancel", 32, 139, 0.44f, colors.accentDark);
            }
            if (updateRestartPrompt)
            {
                UI::FillRect(12, 78, 296, 86, colors.line);
                UI::FillRect(14, 80, 292, 82, colors.panel);
                UI::DrawText("Update installed", 25, 91, 0.58f, colors.ink);
                UI::DrawText("Reboot to apply the update.", 25, 117, 0.39f, colors.muted);
                UI::DrawText("A Reboot", 25, 140, 0.42f, colors.accentDark);
                UI::DrawText("B Ignore", 174, 140, 0.42f, colors.ink);
            }
            if (updatePrompt)
            {
                UI::FillRect(18, 70, 284, 94, colors.line);
                UI::FillRect(20, 72, 280, 90, colors.panel);
                UI::DrawText("Update available", 32, 82, 0.58f, colors.ink);
                UI::DrawText(Settings::UpdateMessage(), 32, 111, 0.34f, colors.muted);
                UI::DrawText("A Download   B Later", 32, 139, 0.46f, colors.accentDark);
            }
            UI::DrawPopup();
            return;
        }
        if (app == Launcher::App::Music)
        {
            if (!musicAudioSetupPrompted)
            {
                musicAudioSetupPrompted = true;
                if (AudioBackend::GetMode() == AudioBackend::Mode::Disabled)
                {
                    musicAudioPrompt = MusicAudioPrompt::Setup;
                    UI::ShowPopup("Audio setup needed",
                        AudioBackend::FirmwareDumpExists() ?
                        "Choose an audio method for Music.\n\nA: Enable OpenDSP\nX: Use DSP dump\nB: Ignore" :
                        "Choose an audio method for Music.\n\nA: Enable OpenDSP\nX: Dump DSP firmware\nB: Ignore");
                }
            }
            if (!musicLoaded && !musicScanActive)
                StartMusicScan();
            if (musicScanActive)
                ProcessMusicScanBatch();
            if (ndspReady && wavBuffer.status == NDSP_WBUF_DONE && musicCurrentPath[0])
            {
                ndspReady = false;
                if (musicRepeatMode != 2) musicCurrentPath[0] = 0;
                AdvanceMusic();
            }
            if (AudioDecoder::IsFinished() && musicCurrentPath[0])
            {
                if (musicRepeatMode != 2) musicCurrentPath[0] = 0;
                AdvanceMusic();
            }
            DrawMusic(colors);
            return;
        }
        if (app == Launcher::App::Notes)
        {
            if (!notesLoaded)
                LoadNotes();
            DrawNotes(colors);
            if (actionMenu == ActionMenu::Note)
                DrawActionMenu(colors);
            return;
        }
        if (app == Launcher::App::Power)
        {
            DrawPower(colors);
            return;
        }
        if (app == Launcher::App::Store)
        {
            DrawStore(colors);
            UI::DrawPopup();
            return;
        }
        if (app == Launcher::App::Help)
        {
            DrawHelp(colors);
            return;
        }
        UI::DrawText("This module is planned for a later v0.2 release slice.", 18, 40,
            0.48f, colors.ink);
        UI::DrawText("B Back to launcher", 18, 216, 0.40f, colors.accentDark);
    }

    Launcher::App Update(Launcher::App app, u32 pressed, bool touchPressed,
        bool touchDown, const touchPosition& touch, char* path, unsigned pathSize)
    {
        if (app != Launcher::App::Music)
        {
            musicAudioSetupPrompted = false;
            if (musicAudioPrompt == MusicAudioPrompt::Setup)
                musicAudioPrompt = MusicAudioPrompt::None;
        }
        // Convert touchscreen drags into the same navigation events used by
        // physical controls. This keeps each module's existing bounds checks
        // and selection logic in one place instead of duplicating scroll code.
        static bool moduleTouchTracking = false;
        static bool moduleTouchDragged = false;
        static int moduleTouchLastX = 0;
        static int moduleTouchLastY = 0;
        static int moduleSwipeX = 0;
        static int moduleSwipeY = 0;
        const bool drawingSurfaceActive =
            app == Launcher::App::Notes && noteOpen && noteDrawing;
        if (touchDown && !moduleTouchTracking)
        {
            moduleTouchTracking = true;
            moduleTouchDragged = false;
            moduleTouchLastX = touch.px;
            moduleTouchLastY = touch.py;
            moduleSwipeX = moduleSwipeY = 0;
        }
        else if (touchDown && moduleTouchTracking)
        {
            const int dx = touch.px - moduleTouchLastX;
            const int dy = touch.py - moduleTouchLastY;
            moduleSwipeX += dx;
            moduleSwipeY += dy;
            moduleTouchLastX = touch.px;
            moduleTouchLastY = touch.py;
            if (std::abs(moduleSwipeX) >= 12 || std::abs(moduleSwipeY) >= 12)
                moduleTouchDragged = true;

            // Notes drawing owns the entire touch stream while the canvas is
            // active. Never turn a pen stroke into menu navigation.
            if (!drawingSurfaceActive)
            {
                if (std::abs(moduleSwipeY) >= 24)
                {
                    pressed |= moduleSwipeY < 0 ? KEY_DOWN : KEY_UP;
                    moduleSwipeY = 0;
                }
                if (std::abs(moduleSwipeX) >= 30)
                {
                    pressed |= moduleSwipeX < 0 ? KEY_RIGHT : KEY_LEFT;
                    moduleSwipeX = 0;
                }
            }
        }
        else if (!touchDown && moduleTouchTracking)
        {
            // Module taps are delivered on release. If the finger moved, eat
            // the release so a scroll gesture cannot also activate a row.
            if (moduleTouchDragged)
                touchPressed = false;
            moduleTouchTracking = false;
            moduleTouchDragged = false;
            moduleSwipeX = moduleSwipeY = 0;
        }

        // START is the global emergency return-to-launcher control. Handle it
        // before popup and per-app input so every app responds consistently.

        // Handle diagnostic popups before module-specific navigation. Without
        // this gate, Up/Down are consumed by each module's own list controls.
        if (UI::PopupVisible())
        {
            if (pressed & (KEY_UP | KEY_CPAD_UP)) UI::ScrollPopup(-3);
            if (pressed & (KEY_DOWN | KEY_CPAD_DOWN)) UI::ScrollPopup(3);
            if (pressed & (KEY_A | KEY_B)) UI::DismissPopup();
            return app;
        }

        if ((pressed & KEY_START) && !installActive)
            return Launcher::App::Count;
        if (app == Launcher::App::YACM && (pressed & KEY_B))
        {
            if (actionMenu != ActionMenu::None)
            {
                actionMenu = ActionMenu::None;
                actionConfirm = false;
                return app;
            }
            if (yacmView == VIEW_BROWSER &&
                std::strcmp(currentPath, "sdmc:/") != 0)
            {
                ParentDirectory();
                CopyString(path, pathSize, currentPath);
                return app;
            }
            if (yacmView == VIEW_START)
                return Launcher::App::Count;
            if (yacmView == VIEW_TITLES && titleDetails)
            {
                titleDetails = false;
                return app;
            }
            yacmView = VIEW_START;
            titleDetails = false;
            installConfirm = false;
            return app;
        }
        if (app == Launcher::App::YACM)
        {
            if (std::strcmp(currentPath, path) != 0)
            {
                std::snprintf(currentPath, sizeof(currentPath), "%s", path);
                directoryLoaded = false;
            }
            if (!directoryLoaded)
                LoadDirectory(currentPath);
            if (actionMenu == ActionMenu::Title)
            {
                if (pressed & KEY_B) { actionMenu = ActionMenu::None; actionConfirm = false; return app; }
                if (pressed & KEY_UP && actionSelection > 0) { --actionSelection; actionConfirm = false; }
                if (pressed & KEY_DOWN && actionSelection < 1) { ++actionSelection; actionConfirm = false; }
                if (touchPressed && touch.py >= 72 && touch.py < 122)
                {
                    const int nextSelection = (static_cast<int>(touch.py) - 72) / 25;
                    if (nextSelection != actionSelection) actionConfirm = false;
                    actionSelection = nextSelection;
                }
                if (pressed & KEY_B || (touchPressed && touch.py >= 130))
                {
                    actionMenu = ActionMenu::None;
                    actionConfirm = false;
                }
                else if (pressed & KEY_A ||
                    (touchPressed && touch.py >= 72 && touch.py < 122))
                    ExecuteTitleAction();
                return app;
            }
            if (actionMenu == ActionMenu::Cia || actionMenu == ActionMenu::File)
            {
                if (pressed & KEY_B) { actionMenu = ActionMenu::None; actionConfirm = false; return app; }
                const bool themeBody = actionMenu == ActionMenu::File &&
                    selectedEntry < entryCount && IsBodyLZ(entries[selectedEntry].name);
                const int maxAction = actionMenu == ActionMenu::Cia ? 5 :
                    actionMenu == ActionMenu::File && themeBody ? 2 : 1;
                const int firstY = actionMenu == ActionMenu::Cia ? 88 : 91;
                const int rowGap = actionMenu == ActionMenu::Cia ? 20 : 25;
                if (pressed & KEY_UP && actionSelection > 0) --actionSelection;
                if (pressed & KEY_DOWN && actionSelection < maxAction) ++actionSelection;
                if (touchPressed && touch.py >= firstY - 8 && touch.py < firstY + (maxAction + 1) * rowGap)
                {
                    actionSelection = (static_cast<int>(touch.py) - firstY + 8) / rowGap;
                    if (actionSelection > maxAction) actionSelection = maxAction;
                }
                if (pressed & KEY_B || (touchPressed && touch.py >= 216))
                {
                    actionMenu = ActionMenu::None;
                    actionConfirm = false;
                }
                else if (pressed & KEY_A ||
                    (touchPressed && touch.py >= firstY - 8 && touch.py < firstY + (maxAction + 1) * rowGap))
                {
                    if (actionMenu == ActionMenu::Cia) ExecuteCiaAction();
                    else ExecuteFileAction();
                }
                return app;
            }
            // B returns to the YACM hub from every tool section. The browser,
            // queue, and title-details views keep their own deeper back behavior.
            if ((pressed & KEY_B) && yacmView != VIEW_BROWSER &&
                yacmView != VIEW_QUEUE)
            {
                if (yacmView == VIEW_TITLES && titleDetails)
                    titleDetails = false;
                else
                    yacmView = VIEW_START;
                return app;
            }
            if (yacmView == VIEW_START)
            {
                if (pressed & KEY_UP && yacmStartSelection > 0) --yacmStartSelection;
                if (pressed & KEY_DOWN && yacmStartSelection < 6) ++yacmStartSelection;
                if (touchPressed && touch.py >= 65 && touch.py < 212)
                {
                    yacmStartSelection = (static_cast<int>(touch.py) - 65) / 21;
                    if (yacmStartSelection > 6) yacmStartSelection = 6;
                }
                if (pressed & KEY_B) return Launcher::App::Count;
                if ((pressed & KEY_A) || (touchPressed && touch.py >= 65 && touch.py < 212))
                {
                    switch (yacmStartSelection)
                    {
                        case 0: ciaOnly = false; yacmView = VIEW_BROWSER; break;
                        case 1: ciaOnly = true; yacmView = VIEW_BROWSER; break;
                        case 2: yacmView = VIEW_TITLES; break;
                        case 3: yacmView = VIEW_STORAGE; break;
                        case 4: yacmView = VIEW_QUEUE; break;
                        case 5: yacmView = VIEW_TRANSFER; break;
                        case 6: yacmView = VIEW_QR; break;
                    }
                }
                return app;
            }
            if (pressed & (KEY_LEFT | KEY_L)) yacmView = (yacmView + 5) % 6;
            if (pressed & (KEY_RIGHT | KEY_R)) yacmView = (yacmView + 1) % 6;
            if (touchPressed && touch.py >= 16 && touch.py < 45)
            {
                if (touch.px < 55) yacmView = VIEW_BROWSER;
                else if (touch.px < 109) yacmView = VIEW_TITLES;
                else if (touch.px < 147) yacmView = VIEW_STORAGE;
                else if (touch.px < 197) yacmView = VIEW_QUEUE;
                else if (touch.px < 247) yacmView = VIEW_TRANSFER;
                else yacmView = VIEW_QR;
            }
            if (yacmView == VIEW_BROWSER)
            {
                if (pressed & KEY_UP && selectedEntry > 0)
                {
                    --selectedEntry;
                    if (selectedEntry < entryScroll)
                        entryScroll = selectedEntry;
                }
                if (pressed & KEY_DOWN && selectedEntry + 1 < entryCount)
                {
                    ++selectedEntry;
                    if (selectedEntry >= entryScroll + 10)
                        entryScroll = selectedEntry - 9;
                }
                if (pressed & KEY_X)
                    LoadDirectory(currentPath);
                if (pressed & KEY_Y)
                {
                    ciaOnly = !ciaOnly;
                    LoadDirectory(currentPath);
                    SetStatus(ciaOnly ? "CIA filter enabled" : "CIA filter disabled");
                }
                if (touchPressed && touch.py >= 70 && touch.py < 210)
                {
                    const int row = (static_cast<int>(touch.py) - 70) / 14;
                    const int candidate = entryScroll + row;
                    if (candidate < entryCount)
                    {
                        selectedEntry = candidate;
                        EnterSelected();
                    }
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
            else if (yacmView == VIEW_TITLES)
            {
                if (!titlesLoaded)
                    LoadInstalledTitles();
                if (titleDetails)
                {
                    if (pressed & KEY_B || (touchPressed && touch.py >= 210))
                        titleDetails = false;
                    return app;
                }
                if (pressed & KEY_UP && selectedTitle > 0)
                {
                    --selectedTitle;
                    if (selectedTitle < titleScroll) titleScroll = selectedTitle;
                }
                if (pressed & KEY_DOWN && selectedTitle + 1 < installedTitleCount)
                {
                    ++selectedTitle;
                    if (selectedTitle >= titleScroll + 10) titleScroll = selectedTitle - 9;
                }
                if (pressed & KEY_Y)
                {
                    hideNumericTitles = !hideNumericTitles;
                    titlesLoaded = false;
                    LoadInstalledTitles();
                    SetStatus(hideNumericTitles ? "Numeric titles hidden" : "All titles shown");
                }
                if (pressed & KEY_X)
                {
                    titlesLoaded = false;
                    LoadInstalledTitles();
                    SetStatus("Installed titles refreshed");
                }
                if (touchPressed && touch.py >= 66 && touch.py < 206)
                {
                    selectedTitle = titleScroll + (static_cast<int>(touch.py) - 66) / 14;
                    if (selectedTitle < installedTitleCount && selectedTitle < titleScroll + 10)
                    {
                        actionMenu = ActionMenu::Title;
                        actionSelection = 0;
                        actionConfirm = false;
                    }
                }
                else if (pressed & KEY_A)
                {
                    actionMenu = ActionMenu::Title;
                    actionSelection = 0;
                    actionConfirm = false;
                }
            }
            else if (yacmView == VIEW_QUEUE)
            {
                if (pressed & KEY_X)
                {
                    queueCount = 0;
                    installConfirm = false;
                    installAllConfirm = false;
                    SetStatus("Install queue cleared");
                }
                if (pressed & KEY_A)
                {
                    installAllConfirm = false;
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
                if (pressed & KEY_Y)
                {
                    installConfirm = false;
                    if (queueCount == 0)
                        SetStatus("Install queue is empty");
                    else if (!installAllConfirm)
                        installAllConfirm = true;
                    else
                    {
                        installAllConfirm = false;
                        int installed = 0;
                        while (queueCount > 0)
                        {
                            if (!InstallCia(queuedFiles[0]))
                            {
                                char failure[64] = {};
                                std::snprintf(failure, sizeof(failure), "%s", statusMessage);
                                std::snprintf(statusMessage, sizeof(statusMessage),
                                    "Stopped after %d: %.32s", installed,
                                    failure[0] ? failure : "install failed");
                                break;
                            }
                            for (int index = 1; index < queueCount; ++index)
                                std::snprintf(queuedFiles[index - 1], sizeof(queuedFiles[index - 1]),
                                    "%s", queuedFiles[index]);
                            --queueCount;
                            ++installed;
                        }
                        if (queueCount == 0)
                            SetStatus("All queued CIAs installed");
                    }
                }
                if (pressed & KEY_B)
                {
                    installConfirm = false;
                    installAllConfirm = false;
                    yacmView = VIEW_BROWSER;
                }
            }
            else if (yacmView == VIEW_TRANSFER)
            {
                if (pressed & KEY_A)
                    ReceiveNearbyCia();
            }
            else if (yacmView == VIEW_QR)
            {
                if (qrAwaitingConfirm)
                {
                    if (pressed & KEY_A)
                    {
                        qrAwaitingConfirm = false;
                        std::snprintf(qrStatus, sizeof(qrStatus), "Payload confirmed; not opened");
                        SetStatus("QR payload confirmed");
                    }
                    else if (pressed & KEY_B)
                    {
                        qrAwaitingConfirm = false;
                        qrHasResult = false;
                        qrResult[0] = '\0';
                        std::snprintf(qrStatus, sizeof(qrStatus), "Payload discarded");
                        SetStatus("QR payload discarded");
                    }
                }
                else if (pressed & KEY_A)
                {
                    char error[64] = {};
                    qrResult[0] = '\0';
                    qrHasResult = false;
                    SetStatus("Scanning QR code");
                    if (ThemeQR::ScanText(qrResult, sizeof(qrResult), error, sizeof(error)))
                    {
                        qrHasResult = true;
                        qrAwaitingConfirm = true;
                        std::snprintf(qrStatus, sizeof(qrStatus), "Found %u characters; review below",
                            static_cast<unsigned>(std::strlen(qrResult)));
                        SetStatus("QR code detected; awaiting confirmation");
                    }
                    else
                    {
                        qrAwaitingConfirm = false;
                        std::snprintf(qrStatus, sizeof(qrStatus), "%.63s", error);
                        SetStatus("QR scan ended");
                    }
                }
            }
            if (touchPressed && touch.py >= 220 && touch.px < 160)
                return Launcher::App::Count;
            return app;
        }
        if (app == Launcher::App::Settings)
        {
            if (UI::PopupVisible()) { if (pressed & (KEY_A | KEY_B)) UI::DismissPopup(); return app; }
            if (themeManagerOpen)
            {
                if (pressed & KEY_B) { themeManagerOpen = false; themeDeleteConfirm = false; return app; }
                if (pressed & KEY_UP && importedThemeSelected > 0) --importedThemeSelected;
                if (pressed & KEY_DOWN && importedThemeSelected + 1 < importedThemeCount) ++importedThemeSelected;
                if (pressed & (KEY_LEFT | KEY_L)) themeAssignTarget = (themeAssignTarget + 8) % 9;
                if (pressed & (KEY_RIGHT | KEY_R)) themeAssignTarget = (themeAssignTarget + 1) % 9;
                if (importedThemeSelected < importedThemeScroll) importedThemeScroll = importedThemeSelected;
                if (importedThemeSelected >= importedThemeScroll + 7) importedThemeScroll = importedThemeSelected - 6;
                if (touchPressed && touch.py >= 36 && touch.py < 60)
                    themeAssignTarget = (themeAssignTarget + 1) % 9;
                if (touchPressed && touch.py >= 192 && touch.py < 216)
                {
                    if (touch.px >= 250) { themeManagerOpen = false; themeDeleteConfirm = false; return app; }
                    if (touch.px >= 82 && touch.px < 170) { themeDeleteConfirm = false; ImportAnemoneTheme(); return app; }
                    if (touch.px >= 174 && touch.px < 246 && importedThemeSelected < importedThemeCount)
                    {
                        if (!themeDeleteConfirm) { themeDeleteConfirm = true; SetStatus("Tap DELETE again to confirm"); }
                        else
                        {
                            SetStatus(DeleteImportedTheme(importedThemeSelected) ?
                                "Imported theme deleted" : "Could not delete theme folder");
                            themeDeleteConfirm = false;
                        }
                        return app;
                    }
                    if (touch.px < 82 && importedThemeSelected < importedThemeCount)
                    {
                        if (themeAssignTarget == 8)
                            ImportedThemePrefs::SetGlobal(importedThemeNames[importedThemeSelected]);
                        else
                            ImportedThemePrefs::SetForModule(static_cast<u8>(themeAssignTarget),
                                importedThemeNames[importedThemeSelected]);
                        SetStatus("Imported theme applied");
                        themeDeleteConfirm = false;
                        return app;
                    }
                }
                if (pressed & KEY_Y) { themeDeleteConfirm = false; ImportAnemoneTheme(); return app; }
                if ((pressed & KEY_A) && importedThemeSelected < importedThemeCount)
                {
                    if (themeAssignTarget == 8)
                        ImportedThemePrefs::SetGlobal(importedThemeNames[importedThemeSelected]);
                    else
                        ImportedThemePrefs::SetForModule(static_cast<u8>(themeAssignTarget),
                            importedThemeNames[importedThemeSelected]);
                    std::snprintf(statusMessage, sizeof(statusMessage), "Applied %.38s",
                        importedThemeNames[importedThemeSelected]);
                    themeDeleteConfirm = false;
                }
                if (pressed & KEY_X && importedThemeSelected < importedThemeCount)
                {
                    if (!themeDeleteConfirm) { themeDeleteConfirm = true; SetStatus("Press X again to delete"); }
                    else
                    {
                        SetStatus(DeleteImportedTheme(importedThemeSelected) ?
                            "Imported theme deleted" : "Could not delete theme folder");
                        themeDeleteConfirm = false;
                    }
                }
                if (touchPressed && touch.py >= 67 && touch.py < 186)
                {
                    const int index = importedThemeScroll + (touch.py - 67) / 17;
                    if (index < importedThemeCount) importedThemeSelected = index;
                }
                return app;
            }
            int nextSection = settingsSection;
            if (pressed & KEY_L) nextSection = (settingsSection + 3) % 4;
            if (pressed & KEY_R) nextSection = (settingsSection + 1) % 4;
            if (touchPressed && touch.py >= 16 && touch.py < 45) nextSection = touch.px < 80 ? 0 : touch.px < 156 ? 1 : touch.px < 232 ? 2 : 3;
            if (nextSection != settingsSection) { settingsSection = nextSection; settingsItem = 0; settingsResetConfirm = false; }
            if (settingsSection == 0)
            {
                if (touchPressed)
                {
                    if (touch.py >= 79 && touch.py < 102) { settingsItem = 0; pressed |= KEY_A; }
                    else if (touch.py >= 103 && touch.py < 126) { settingsItem = 1; pressed |= KEY_A; }
                    else if (touch.py >= 127 && touch.py < 150) { settingsItem = 2; pressed |= KEY_A; }
                    else if (touch.py >= 164 && touch.py < 186)
                    {
                        if (touch.px < 176) { settingsItem = 3; pressed |= KEY_A; }
                        else { settingsItem = 4; pressed |= KEY_A; }
                    }
                    else if (touch.py >= 190 && touch.py < 215)
                    {
                        if (touch.px < 176) { settingsItem = 5; pressed |= KEY_A; }
                        else { settingsItem = 6; pressed |= KEY_A; }
                    }
                    else if (touch.py >= 222 && touch.py < 240 && touch.px < 176)
                    { settingsItem = 7; pressed |= KEY_A; }
                }
                if (pressed & KEY_UP && settingsItem > 0) --settingsItem;
                if (pressed & KEY_DOWN && settingsItem < 7) ++settingsItem;
                if ((pressed & KEY_A) && settingsItem == 3)
                    EditStoreDownloadLimit();
                else if ((pressed & KEY_A) && settingsItem == 4)
                {
                    const u32 current = Settings::Current().storeDownloadLimitMiB;
                    Settings::SetStoreDownloadLimitMiB(current == 0 ? Settings::Current().storePreviousLimitMiB : 0);
                    std::snprintf(storeMessage, sizeof(storeMessage), current == 0 ?
                        "Previous Store size limit restored" : "Store size limit disabled");
                }
                else if ((pressed & KEY_A) && settingsItem == 5)
                    EditYacmListingLimit();
                else if ((pressed & KEY_A) && settingsItem == 6)
                {
                    const u32 current = Settings::Current().yacmListingLimit;
                    Settings::SetYacmListingLimit(current == 0 ? 256 : 0);
                }
                else if ((pressed & KEY_A) && settingsItem == 7)
                {
                    if (!settingsResetConfirm)
                    {
                        settingsResetConfirm = true;
                        SetStatus("Press A again to reset settings");
                    }
                    else
                    {
                        Settings::Reset();
                        AudioBackend::SetPreferredMode(AudioBackend::OpenDSPSupported() ?
                            AudioBackend::Mode::OpenDSP : AudioBackend::FirmwareDumpExists() ?
                                AudioBackend::Mode::FirmwareDump : AudioBackend::Mode::Disabled);
                        AudioBackend::SetDontShowAgain(false);
                        settingsResetConfirm = false;
                        settingsItem = 0;
                        SetStatus("Settings restored to defaults");
                    }
                }
                else if (pressed & KEY_A)
                {
                    if (settingsItem == 0) Settings::SetAnimations(!Settings::Current().animations);
                    else if (settingsItem == 1) Settings::ToggleAutoCheckUpdates();
                    else if (settingsItem == 2) Settings::ToggleExtensiveErrors();
                    Settings::Save();
                }
            }
            else if (settingsSection == 2)
            {
                if (touchPressed && touch.py >= 62 && touch.py < 132) { settingsItem = 0; pressed |= KEY_A; }
                else if (touchPressed && touch.py >= 140 && touch.py < 182) { settingsItem = 1; pressed |= KEY_A; }
                if (pressed & KEY_UP && settingsItem > 0) --settingsItem;
                if (pressed & KEY_DOWN && settingsItem < 1) ++settingsItem;
                if (pressed & (KEY_A | KEY_LEFT | KEY_RIGHT))
                {
                    if (settingsItem == 0)
                    {
                        unsigned next = (static_cast<unsigned>(AudioBackend::PreferredMode()) + 1) % 3;
                        if (!AudioBackend::OpenDSPSupported() && next == 1 &&
                            AudioBackend::PreferredMode() == AudioBackend::Mode::Disabled)
                            next = 2;
                        if (!AudioBackend::OpenDSPSupported() && next == 1 &&
                            AudioBackend::PreferredMode() == AudioBackend::Mode::FirmwareDump)
                            next = 2;
                        const AudioBackend::Mode nextMode = static_cast<AudioBackend::Mode>(next);
                        UI::DrawLoadingScreen("Console audio", nextMode == AudioBackend::Mode::OpenDSP ?
                            "Selecting recommended OpenDSP" : nextMode == AudioBackend::Mode::FirmwareDump ?
                            "Selecting DSP firmware dump" : "Disabling 3DSML audio");
                        AudioBackend::SetPreferredMode(nextMode);
                    }
                    else
                        AudioBackend::SetDontShowAgain(!AudioBackend::DontShowAgain());
                }
            }
            else if (settingsSection == 3)
            {
                if (pressed & KEY_UP && settingsItem > 0) --settingsItem;
                if (pressed & KEY_DOWN && settingsItem < 7) ++settingsItem;
                if (pressed & (KEY_A | KEY_LEFT | KEY_RIGHT))
                {
                    const u8 current = Settings::Current().moduleThemes[settingsItem];
                    const unsigned optionCount = static_cast<unsigned>(Settings::Theme::Count) + 1;
                    const unsigned currentOption = current == 255 ? 0 : static_cast<unsigned>(current) + 1;
                    const bool forward = (pressed & KEY_LEFT) == 0;
                    const unsigned nextOption = forward ? (currentOption + 1) % optionCount :
                        (currentOption + optionCount - 1) % optionCount;
                    if (nextOption == 0) Settings::ClearModuleTheme(static_cast<u8>(settingsItem));
                    else Settings::SetModuleTheme(static_cast<u8>(settingsItem),
                        static_cast<Settings::Theme>(nextOption - 1));
                }
                if (pressed & KEY_X)
                    Settings::ClearModuleTheme(static_cast<u8>(settingsItem));
                if (touchPressed && touch.py >= 70 && touch.py < 225)
                {
                    const int row = (touch.py - 70) / 17;
                    if (row >= 0 && row < 8)
                    {
                        settingsItem = row;
                        if (touch.px >= 160)
                        {
                            const u8 current = Settings::Current().moduleThemes[row];
                            const unsigned optionCount = static_cast<unsigned>(Settings::Theme::Count) + 1;
                            const unsigned currentOption = current == 255 ? 0 : static_cast<unsigned>(current) + 1;
                            const unsigned nextOption = (currentOption + 1) % optionCount;
                            if (nextOption == 0) Settings::ClearModuleTheme(static_cast<u8>(row));
                            else Settings::SetModuleTheme(static_cast<u8>(row),
                                static_cast<Settings::Theme>(nextOption - 1));
                        }
                    }
                }
            }
            else if (settingsSection == 1)
            {
                if (pressed & KEY_Y)
                {
                    themeManagerOpen = true;
                    themeDeleteConfirm = false;
                    themeAssignTarget = 8;
                    LoadImportedThemes();
                    return app;
                }
                const int maxThemeItem = Settings::Current().layout == Settings::Layout::List ? 1 : 2;
                if (settingsItem > maxThemeItem) settingsItem = maxThemeItem;
                if (pressed & KEY_UP && settingsItem > 0) --settingsItem;
                if (pressed & KEY_DOWN && settingsItem < maxThemeItem) ++settingsItem;
                if (pressed & KEY_A)
                {
                    if (settingsItem == 0) Settings::NextTheme();
                    else if (settingsItem == 1)
                    {
                        const Settings::Layout next = Settings::NextLayout();
                        UI::DrawLoadingScreen("Launcher layout",
                            next == Settings::Layout::List ? "Switching to List view" :
                            next == Settings::Layout::Grid ? "Switching to Grid view" :
                            "Switching to Regular view");
                    }
                    else if (settingsItem == 2 && Settings::Current().layout == Settings::Layout::Grid)
                        Settings::SetGridRows(Settings::Current().gridRows % 3 + 1);
                    else if (settingsItem == 2 && Settings::Current().layout == Settings::Layout::Regular)
                    {
                        const u8 spacing = Settings::Current().iconSpacing == 8 ? 12 :
                            Settings::Current().iconSpacing == 12 ? 16 : 8;
                        Settings::SetIconSpacing(spacing);
                    }
                    Settings::Save();
                }
                if (pressed & (KEY_LEFT | KEY_RIGHT))
                {
                    const bool right = (pressed & KEY_RIGHT) != 0;
                    if (settingsItem == 0)
                    {
                        if (right) Settings::NextTheme();
                        else Settings::PreviousTheme();
                    }
                    else if (settingsItem == 1)
                    {
                        Settings::Layout next = Settings::Current().layout;
                        next = right ? static_cast<Settings::Layout>((static_cast<unsigned>(next) + 1) % 3) :
                            static_cast<Settings::Layout>((static_cast<unsigned>(next) + 2) % 3);
                        UI::DrawLoadingScreen("Launcher layout",
                            next == Settings::Layout::List ? "Switching to List view" :
                            next == Settings::Layout::Grid ? "Switching to Grid view" :
                            "Switching to Regular view");
                        Settings::SetLayout(next);
                    }
                    else if (settingsItem == 2 && Settings::Current().layout == Settings::Layout::Grid)
                    {
                        const u8 rows = Settings::Current().gridRows;
                        Settings::SetGridRows(right ? (rows % 3) + 1 : (rows == 1 ? 3 : rows - 1));
                    }
                    else if (settingsItem == 2 && Settings::Current().layout == Settings::Layout::Regular)
                    {
                        const u8 spacing = Settings::Current().iconSpacing;
                        Settings::SetIconSpacing(right ? (spacing == 8 ? 12 : spacing == 12 ? 16 : 8) :
                            (spacing == 8 ? 16 : spacing == 12 ? 8 : 12));
                    }
                    Settings::Save();
                }
                if (touchPressed)
                {
                    if (touch.py >= 92 && touch.py < 115 && touch.px >= 210)
                    {
                        themeManagerOpen = true;
                        themeDeleteConfirm = false;
                        themeAssignTarget = 8;
                        LoadImportedThemes();
                        return app;
                    }
                    else if (touch.py >= 69 && touch.py < 92)
                    { settingsItem = 0; Settings::NextTheme(); Settings::Save(); }
                    else if (touch.py >= 137 && touch.py < 162)
                    {
                        if (touch.px >= 18 && touch.px < 106)
                        {
                            UI::DrawLoadingScreen("Launcher layout", "Switching to Regular view");
                            Settings::SetLayout(Settings::Layout::Regular);
                            settingsItem = 1;
                            Settings::Save();
                        }
                        else if (touch.px >= 112 && touch.px < 200)
                        {
                            UI::DrawLoadingScreen("Launcher layout", "Switching to List view");
                            Settings::SetLayout(Settings::Layout::List);
                            settingsItem = 1;
                            Settings::Save();
                        }
                        else if (touch.px >= 206 && touch.px < 294)
                        {
                            UI::DrawLoadingScreen("Launcher layout", "Switching to Grid view");
                            Settings::SetLayout(Settings::Layout::Grid);
                            settingsItem = 1;
                            Settings::Save();
                        }
                    }
                    else if (touch.py >= 187 && touch.py < 212 && Settings::Current().layout == Settings::Layout::Grid)
                    {
                        u8 rows = 0;
                        if (touch.px >= 18 && touch.px < 106) rows = 1;
                        else if (touch.px >= 112 && touch.px < 200) rows = 2;
                        else if (touch.px >= 206 && touch.px < 294) rows = 3;
                        if (rows)
                        {
                            settingsItem = 2;
                            Settings::SetGridRows(rows);
                            Settings::Save();
                        }
                    }
                    else if (Settings::Current().layout == Settings::Layout::Regular &&
                        touch.py >= 209 && touch.py < 234)
                    {
                        u8 spacing = 0;
                        if (touch.px >= 18 && touch.px < 106) spacing = 8;
                        else if (touch.px >= 112 && touch.px < 200) spacing = 12;
                        else if (touch.px >= 206 && touch.px < 294) spacing = 16;
                        if (spacing)
                        {
                            settingsItem = 2;
                            Settings::SetIconSpacing(spacing);
                            Settings::Save();
                        }
                    }
                }
            }
            if (settingsSection == 0 && settingsResetConfirm && (pressed & KEY_B))
            {
                settingsResetConfirm = false;
                SetStatus("Reset cancelled");
            }
        }
        if (app == Launcher::App::Updater)
        {
            if (networkRepairOpen)
            {
                if (networkRepairHelp)
                {
                    if ((pressed & KEY_B) || (touchPressed && touch.py >= 210))
                        networkRepairHelp = 0;
                    return app;
                }
                if (pressed & KEY_B || (touchPressed && touch.py >= 216))
                {
                    networkRepairOpen = false;
                    networkRepairHelp = 0;
                }
                else if (pressed & KEY_A || (touchPressed && touch.py >= 168 && touch.py < 194))
                    ScanNetworkRepair();
                else if (pressed & KEY_X || (touchPressed && touch.py >= 194 && touch.py < 216 && touch.px < 160))
                    networkRepairHelp = 1;
                else if (pressed & KEY_Y || (touchPressed && touch.py >= 194 && touch.py < 216 && touch.px >= 160))
                    networkRepairHelp = 2;
                return app;
            }
            if (UI::PopupVisible())
            {
                if (pressed & (KEY_A | KEY_B)) UI::DismissPopup();
                return app;
            }
            if (updateRestartPrompt)
            {
                if ((pressed & KEY_B) ||
                    (touchPressed && touch.py >= 132 && touch.px >= 160))
                    updateRestartPrompt = false;
                else if ((pressed & KEY_A) ||
                    (touchPressed && touch.py >= 132 && touch.px < 160))
                {
                    updateRestartPrompt = false;
                    Result result = ptmSysmInit();
                    if (R_SUCCEEDED(result))
                    {
                        result = PTMSYSM_RebootAsync(0);
                        if (R_FAILED(result))
                            ptmSysmExit();
                    }
                    if (R_FAILED(result))
                        UI::ShowPopup("Reboot failed",
                            "The update is installed. Restart the console manually to apply it.");
                }
                return app;
            }
            if (reinstallPrompt)
            {
                if ((pressed & KEY_B) || (touchPressed && touch.py >= 126 && touch.px >= 160))
                    reinstallPrompt = false;
                else if ((pressed & KEY_A) ||
                    (touchPressed && touch.py >= 126 && touch.py < 166 && touch.px < 160))
                {
                    reinstallPrompt = false;
                    UI::DrawLoadingScreen("Updater", "Downloading the current version build");
                    if (!Settings::DownloadCurrentVersionBuild())
                        UI::ShowPopup("Reinstall download failed", Settings::UpdateMessage());
                    else
                    {
                        UI::DrawLoadingScreen("Updater", "Reinstalling the downloaded CIA");
                        if (!InstallDownloadedUpdate())
                            UI::ShowPopup("Reinstall failed", "The CIA was downloaded but could not be installed. See YACM status.");
                        else
                            updateRestartPrompt = true;
                    }
                }
                return app;
            }
            if (updatePrompt)
            {
                if ((pressed & KEY_B) || (touchPressed && touch.py >= 126 && touch.px >= 160))
                    updatePrompt = false;
                else if (pressed & KEY_X)
                {
                    updatePrompt = false;
                    SetStatus("This update ignored until next manual check");
                }
                else if ((pressed & KEY_A) ||
                    (touchPressed && touch.py >= 126 && touch.py < 166 && touch.px < 160))
                {
                    updatePrompt = false;
                    UI::DrawLoadingScreen("Updater", "Downloading the 3DSML update");
                    if (!Settings::DownloadLatestUpdate())
                        UI::ShowPopup("Update download failed", Settings::UpdateMessage());
                    else
                    {
                        UI::DrawLoadingScreen("Updater", "Installing the downloaded CIA");
                        if (!InstallDownloadedUpdate())
                            UI::ShowPopup("Update installation failed", "The CIA was downloaded but could not be installed. See YACM status.");
                        else
                            updateRestartPrompt = true;
                    }
                }
                return app;
            }
            if (touchPressed && touch.py >= 39 && touch.py < 151)
                updaterSelection = (static_cast<int>(touch.py) - 39) / 28;
            if (updaterSelection > 3) updaterSelection = 3;
            if (pressed & KEY_UP && updaterSelection > 0) --updaterSelection;
            if (pressed & KEY_DOWN && updaterSelection < 3) ++updaterSelection;
            const bool updaterSelect = (pressed & KEY_A) ||
                (touchPressed && touch.py >= 39 && touch.py < 151);
            if (updaterSelect && updaterSelection == 0)
            {
                UI::DrawLoadingScreen("Updater", "Checking 3DSML releases");
                if (!Settings::CheckForUpdates())
                    UI::ShowPopup("Update check failed", Settings::UpdateMessage());
                else if (Settings::UpdateAvailable())
                    updatePrompt = true;
                else
                    UI::ShowPopup("No updates found", Settings::UpdateMessage());
            }
            if (updaterSelect && updaterSelection == 1)
                reinstallPrompt = true;
            if (updaterSelect && updaterSelection == 2)
                Settings::ToggleUpdateChannel();
            if (updaterSelect && updaterSelection == 3)
            {
                networkRepairOpen = true;
                networkRepairHelp = 0;
                ScanNetworkRepair();
            }
            if (pressed & KEY_X)
            {
                UI::DrawLoadingScreen("Updater", "Checking 3DSML releases");
                if (!Settings::CheckForUpdates())
                    UI::ShowPopup("Update check failed", Settings::UpdateMessage());
                else if (Settings::UpdateAvailable())
                    updatePrompt = true;
                else
                    UI::ShowPopup("No updates found", Settings::UpdateMessage());
            }
        }
        if (app == Launcher::App::Music)
        {
            if (!musicLoaded)
            {
                if (pressed & KEY_B)
                {
                    CancelMusicScan();
                    return Launcher::App::Count;
                }
                return app;
            }
            if (pressed & KEY_UP && musicSelected > 0)
            {
                --musicSelected;
                musicMarqueeTick = 0;
                musicArtworkTrack[0] = 0;
                musicArtworkRgbPath[0] = 0;
                if (musicSelected < musicScroll)
                    musicScroll = musicSelected;
            }
            if (pressed & KEY_DOWN && musicSelected + 1 < musicEntryCount)
            {
                ++musicSelected;
                musicMarqueeTick = 0;
                musicArtworkTrack[0] = 0;
                musicArtworkRgbPath[0] = 0;
                if (musicSelected >= musicScroll + 7)
                    musicScroll = musicSelected - 6;
            }
            if (musicQueueOpen)
            {
                if (pressed & KEY_R) { musicRecentOpen = !musicRecentOpen; musicQueueSelected = 0; }
                const int visibleCount = musicRecentOpen ? musicRecentCount : musicQueueCount;
                if (pressed & KEY_UP && musicQueueSelected > 0) --musicQueueSelected;
                if (pressed & KEY_DOWN && musicQueueSelected + 1 < visibleCount) ++musicQueueSelected;
                if ((pressed & KEY_A) && musicQueueSelected < visibleCount)
                    PlayMusicPath(musicRecentOpen ? musicRecent[musicQueueSelected] : musicQueue[musicQueueSelected]);
                if ((pressed & KEY_X) && musicQueueSelected < visibleCount)
                {
                    char (*list)[224] = musicRecentOpen ? musicRecent : musicQueue;
                    int* count = musicRecentOpen ? &musicRecentCount : &musicQueueCount;
                    for (int q = musicQueueSelected; q + 1 < *count; ++q)
                        std::memcpy(list[q], list[q + 1], 224);
                    --*count;
                    if (musicQueueSelected >= *count && musicQueueSelected) --musicQueueSelected;
                    SaveMusicLists();
                }
                if (pressed & KEY_Y)
                {
                    SaveMusicList(musicRecentOpen ? "sdmc:/3ds/3DSML/music/recent-export.m3u" :
                        "sdmc:/3ds/3DSML/music/playlist.m3u",
                        musicRecentOpen ? musicRecent : musicQueue, visibleCount);
                    std::snprintf(musicMessage, sizeof(musicMessage), "Exported M3U playlist");
                }
                if (pressed & KEY_B) { musicQueueOpen = false; musicRecentOpen = false; }
                return app;
            }
            if (pressed & KEY_X) ToggleMusicFavorite();
            if (pressed & KEY_A) ActivateMusicSelection();
            if (pressed & KEY_Y) QueueMusicPath(musicEntries[musicSelected].path);
            if (pressed & KEY_R) musicShuffle = !musicShuffle;
            if (pressed & KEY_SELECT)
            {
                musicRepeatMode = (musicRepeatMode + 1) % 3;
                std::snprintf(musicMessage, sizeof(musicMessage), "Repeat: %s",
                    musicRepeatMode == 0 ? "Off" : (musicRepeatMode == 1 ? "All" : "One"));
            }
            if (pressed & KEY_START) musicQueueOpen = true;
            if (pressed & KEY_LEFT && musicVolume > 0) --musicVolume;
            if (pressed & KEY_RIGHT && musicVolume < 10) ++musicVolume;
            if (pressed & (KEY_LEFT | KEY_RIGHT))
            {
                const float volume = static_cast<float>(musicVolume) / 10.0f;
                if (ndspReady)
                {
                    float mix[12] = {};
                    mix[0] = mix[1] = volume;
                    ndspChnSetMix(0, mix);
                    std::snprintf(musicMessage, sizeof(musicMessage), "Volume: %d%%", musicVolume * 10);
                }
                else if (AudioDecoder::SetVolume(volume))
                    std::snprintf(musicMessage, sizeof(musicMessage), "Volume: %d%%", musicVolume * 10);
                else
                    std::snprintf(musicMessage, sizeof(musicMessage), "No active stream volume to change");
            }
            if (pressed & KEY_ZL) SeekWav(false);
            if (pressed & KEY_ZR) SeekWav(true);
            if (pressed & KEY_L)
            {
                musicPaused = !musicPaused;
                if (ndspReady) ndspChnSetPaused(0, musicPaused);
                else AudioDecoder::SetPaused(musicPaused);
                std::snprintf(musicMessage, sizeof(musicMessage),
                    "%s", musicPaused ? "Playback paused" : "Playback resumed");
            }
            if (pressed & KEY_B)
            {
                StopWav();
                AudioDecoder::Stop();
                musicPaused = false;
                musicCurrentPath[0] = 0;
            }
            if (touchPressed && touch.py < 48)
                musicTheme = (musicTheme + 1) % 5;
            if (touchPressed && musicQueueOpen && touch.py >= 92 && touch.py < 190)
            {
                const int candidate = (static_cast<int>(touch.py) - 92) / 13;
                if (candidate < musicQueueCount)
                {
                    musicQueueSelected = candidate;
                    PlayMusicPath(musicQueue[candidate]);
                }
            }
            else if (touchPressed && touch.py >= 66 && touch.py < 171)
            {
                const float rowPosition = musicScrollPosition +
                    (static_cast<float>(touch.py) - 66.0f) / 15.0f;
                const int candidate = static_cast<int>(rowPosition + 0.5f);
                if (candidate < musicEntryCount)
                {
                    musicSelected = candidate;
                    musicMarqueeTick = 0;
                    musicArtworkTrack[0] = 0;
                    musicArtworkRgbPath[0] = 0;
                    ActivateMusicSelection();
                }
            }
            else if (touchPressed && touch.py >= 210)
            {
                if (touch.px < 80)
                {
                    musicPaused = !musicPaused;
                    if (ndspReady) ndspChnSetPaused(0, musicPaused);
                    else AudioDecoder::SetPaused(musicPaused);
                    std::snprintf(musicMessage, sizeof(musicMessage), "%s",
                        musicPaused ? "Playback paused" : "Playback resumed");
                }
                else if (touch.px < 160)
                {
                    StopWav();
                    AudioDecoder::Stop();
                    musicPaused = false;
                    std::snprintf(musicMessage, sizeof(musicMessage), "Playback stopped");
                }
                else if (touch.px < 240)
                    ToggleMusicFavorite();
                else
                    musicQueueOpen = !musicQueueOpen;
            }
        }
        if (app == Launcher::App::Notes)
        {
            if (!notesLoaded)
                LoadNotes();
            if (actionMenu == ActionMenu::Note)
            {
                if (pressed & KEY_UP && actionSelection > 0) --actionSelection;
                if (pressed & KEY_DOWN && actionSelection < 3) ++actionSelection;
                if (touchPressed && touch.py >= 72 && touch.py < 180)
                {
                    actionSelection = (static_cast<int>(touch.py) - 72) / 25;
                    if (actionSelection > 3) actionSelection = 3;
                }
                if (pressed & KEY_B || (touchPressed && touch.py >= 190))
                {
                    actionMenu = ActionMenu::None;
                    actionConfirm = false;
                }
                else if (pressed & KEY_A ||
                    (touchPressed && touch.py >= 72 && touch.py < 180))
                    ExecuteNoteAction();
                return app;
            }
            if (noteOpen)
            {
                if (noteDrawing && touchPressed && touch.py >= 215)
                {
                    SaveDrawing();
                    noteOpen = false;
                    noteDrawing = false;
                    drawingWasDown = false;
                    return app;
                }
                if (!noteDrawing && touchPressed && touch.py >= 215)
                {
                    if (touch.px < 160) EditSelectedNote();
                    else noteOpen = false;
                    return app;
                }
                if (noteDrawing && touchDown && touch.py >= 55 && touch.py < 215)
                    AppendDrawingPoint(static_cast<u16>(touch.px), static_cast<u16>(touch.py));
                if (noteDrawing && !touchDown && drawingWasDown)
                    EndDrawingStroke();
                drawingWasDown = noteDrawing && touchDown;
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
                if (pressed & KEY_UP && noteSelected > 0)
                {
                    --noteSelected;
                    if (noteSelected < noteScroll)
                        noteScroll = noteSelected;
                }
                if (pressed & KEY_DOWN && noteSelected + 1 < noteEntryCount)
                {
                    ++noteSelected;
                    if (noteSelected >= noteScroll + 8)
                        noteScroll = noteSelected - 7;
                }
                if (pressed & KEY_X)
                    CreateNote();
                if (pressed & KEY_Y)
                    CreateDrawing();
                if (pressed & KEY_A)
                {
                    actionMenu = ActionMenu::Note;
                    actionSelection = 0;
                    actionConfirm = false;
                }
                if (touchPressed && touch.py >= 76 && touch.py < 204)
                {
                    noteSelected = noteScroll + (static_cast<int>(touch.py) - 76) / 16;
                    if (noteSelected < noteEntryCount)
                    {
                        actionMenu = ActionMenu::Note;
                        actionSelection = 0;
                        actionConfirm = false;
                    }
                }
                else if (touchPressed && touch.py >= 214)
                {
                    if (touch.px < 160) CreateNote();
                    else CreateDrawing();
                }
            }
        }
        if (app == Launcher::App::Power)
        {
            if (pressed & KEY_UP && powerSelected > 0) --powerSelected;
            if (pressed & KEY_DOWN && powerSelected < 3) ++powerSelected;
            // Apply touch selection before handling A so tapping an item cannot
            // execute the previously highlighted action in the same input frame.
            if (touchPressed && touch.py >= 72 && touch.py < 205)
            {
                powerSelected = (static_cast<int>(touch.py) - 72) / 23;
                if (powerSelected > 3) powerSelected = 3;
                pressed |= KEY_A;
            }
            if (pressed & KEY_A)
            {
                if (powerSelected == 3)
                    return Launcher::App::Count;
                UI::DrawLoadingScreen("Power options", "Preparing the selected action");
                if (powerSelected == 0)
                {
                    Result result = ptmSysmInit();
                    if (R_SUCCEEDED(result))
                    {
                        result = PTMSYSM_ShutdownAsync(0);
                        if (R_FAILED(result)) ptmSysmExit();
                    }
                    if (R_SUCCEEDED(result))
                        return Launcher::App::Count;
                    std::snprintf(powerMessage, sizeof(powerMessage), "Shutdown failed: 0x%08lX",
                        static_cast<unsigned long>(result));
                }
                else if (powerSelected == 1)
                {
                    Result result = ptmSysmInit();
                    if (R_SUCCEEDED(result))
                    {
                        result = PTMSYSM_RebootAsync(0);
                        if (R_FAILED(result)) ptmSysmExit();
                    }
                    if (R_SUCCEEDED(result))
                        return Launcher::App::Count;
                    std::snprintf(powerMessage, sizeof(powerMessage), "Restart failed: 0x%08lX",
                        static_cast<unsigned long>(result));
                }
                else if (powerSelected == 2)
                {
                    constexpr u64 HOMEBREW_LAUNCHER_LOADER = 0x000400000D921E00ULL;
                    Result result = APT_PrepareToDoApplicationJump(0,
                        HOMEBREW_LAUNCHER_LOADER, MEDIATYPE_SD);
                    if (R_SUCCEEDED(result))
                    {
                        // Returning from an APT application jump can leave the
                        // suspended process with invalid graphics/service state.
                        // Save a safe selection and terminate this process so
                        // the next launch starts with fresh resources.
                        Settings::SetLastApp(static_cast<u8>(Launcher::App::Settings));
                        Settings::Save();
                        u8 hmac[0x20] = {};
                        result = APT_DoApplicationJump(nullptr, 0, hmac);
                        if (R_SUCCEEDED(result))
                            svcExitProcess();
                    }
                    if (R_FAILED(result))
                        std::snprintf(powerMessage, sizeof(powerMessage),
                            "HB Launcher handoff failed: 0x%08lX",
                            static_cast<unsigned long>(result));
                    else
                        return Launcher::App::Count;
                }
            }
        }
        if (app == Launcher::App::Store)
        {
            if (!storeScanned)
            {
                storeErrorPending = false;
                UI::DrawLoadingScreen("Store", "Reading the saved catalog");
                LoadStoreCatalog();
                if (storeErrorPending)
                    UI::ShowPopup("Store catalog error", storeMessage);
            }
            if (UI::PopupVisible())
            {
                if (pressed & (KEY_A | KEY_B)) UI::DismissPopup();
                return app;
            }
            if (storeInstallPrompt)
            {
                if (pressed & KEY_A)
                {
                    storeInstallPrompt = false;
                    UI::DrawLoadingScreen("Store installer",
                        storeDownloadedFormat == 1 ? "Installing CIA through system title service" :
                        "Placing 3DSX in the Homebrew Launcher folder");
                    if (!InstallStoreDownload())
                        UI::ShowPopup("Install step failed", storeMessage);
                }
                else if (pressed & KEY_B)
                {
                    storeInstallPrompt = false;
                    std::snprintf(storeMessage, sizeof(storeMessage), "Download kept in 3DSML/downloads");
                }
                return app;
            }
            if (storeOptionsOpen)
            {
                const StoreEntry& entry = storeEntries[storeSelected];
                if (pressed & KEY_B) storeOptionsOpen = false;
                else if (pressed & KEY_UP && storeOptionSelected > 0) --storeOptionSelected;
                else if (pressed & KEY_DOWN && storeOptionSelected + 1 < entry.optionCount) ++storeOptionSelected;
                else if (pressed & KEY_A)
                {
                    storeErrorPending = false;
                    DownloadSelectedStoreEntry();
                    if (storeErrorPending) UI::ShowPopup("Store option unavailable", storeMessage);
                }
                else if (pressed & KEY_X)
                {
                    if (!QueueSelectedStoreEntry()) UI::ShowPopup("Store queue", storeMessage);
                }
                return app;
            }
            if (storeView == 0)
            {
                if (pressed & KEY_B) return Launcher::App::Count;
                if (pressed & KEY_UP && storeMenuSelection > 0) --storeMenuSelection;
                if (pressed & KEY_DOWN && storeMenuSelection < 3) ++storeMenuSelection;
                if (pressed & KEY_A)
                {
                    if (storeMenuSelection == 0)
                    {
                        if (!storeLoaded)
                        {
                            storeErrorPending = false;
                            UI::DrawLoadingScreen("Store", "Downloading Universal-DB");
                            DownloadDefaultStore();
                            if (storeErrorPending) UI::ShowPopup("Store catalog error", storeMessage);
                        }
                        else storeView = 1;
                    }
                    else if (storeMenuSelection == 1) { storeView = 2; storeMenuSelection = 0; }
                    else if (storeMenuSelection == 2) { storeView = 3; storeQueueSelection = 0; }
                    else
                    {
                        storeErrorPending = false;
                        AddStoreUrl();
                        if (storeErrorPending) UI::ShowPopup("Catalog operation failed", storeMessage);
                    }
                }
            }
            else if (storeView == 1)
            {
                if (pressed & KEY_UP && storeSelected > 0) { --storeSelected; if (storeSelected < storeScroll) storeScroll = storeSelected; }
                if (pressed & KEY_DOWN && storeSelected + 1 < storeEntryCount) { ++storeSelected; if (storeSelected >= storeScroll + 8) storeScroll = storeSelected - 7; }
                if (pressed & KEY_A && storeLoaded) { storeOptionsOpen = true; storeOptionSelected = 0; }
                if (pressed & KEY_X)
                {
                    storeErrorPending = false;
                    UI::DrawLoadingScreen("Store", "Refreshing catalog");
                    LoadStoreCatalog();
                    if (storeErrorPending) UI::ShowPopup("Catalog error", storeMessage);
                }
                if (pressed & KEY_B) storeView = 0;
                if (touchPressed && touch.py >= 62 && touch.py < 198)
                {
                    const int index = storeScroll + (static_cast<int>(touch.py) - 66) / 17;
                    if (index >= storeScroll && index < storeEntryCount && index < storeScroll + 8)
                    {
                        storeSelected = index;
                        storeOptionsOpen = true;
                        storeOptionSelected = 0;
                    }
                }
            }
            else if (storeView == 2)
            {
                if (pressed & KEY_UP && storeMenuSelection > 0) --storeMenuSelection;
                if (pressed & KEY_DOWN && storeMenuSelection < 1) ++storeMenuSelection;
                if (pressed & KEY_A)
                {
                    const char* selectedPath = storeMenuSelection == 0 ?
                        "sdmc:/3ds/3DSML/store/universal-db-current.unistore" :
                        "sdmc:/3ds/3DSML/store/custom.unistore";
                    struct stat catalogInfo = {};
                    if (stat(selectedPath, &catalogInfo) == 0)
                    {
                        std::snprintf(storePath, sizeof(storePath), "%s", selectedPath);
                        storeErrorPending = false;
                        LoadStoreCatalog();
                        storeView = 1;
                    }
                    else std::snprintf(storeMessage, sizeof(storeMessage), "That catalog is not downloaded yet");
                }
                if (pressed & KEY_X)
                {
                    storeErrorPending = false;
                    AddStoreUrl();
                    if (storeErrorPending) UI::ShowPopup("Catalog operation failed", storeMessage);
                }
                if (pressed & KEY_B) { storeView = 0; storeMenuSelection = 1; }
            }
            else
            {
                if (pressed & KEY_UP && storeQueueSelection > 0) --storeQueueSelection;
                if (pressed & KEY_DOWN && storeQueueSelection + 1 < storeQueueCount) ++storeQueueSelection;
                if (pressed & KEY_X) { storeQueueCount = 0; storeQueueSelection = 0; std::snprintf(storeMessage, sizeof(storeMessage), "Download queue cleared"); }
                if (pressed & KEY_Y)
                {
                    storeErrorPending = false;
                    ProcessAllStoreQueue();
                    if (storeErrorPending) UI::ShowPopup("Store queue stopped", storeMessage);
                }
                if (pressed & KEY_A)
                {
                    if (storeQueueCount > 0)
                    {
                        storeErrorPending = false;
                        ProcessStoreQueue();
                        if (storeErrorPending) UI::ShowPopup("Store download failed", storeMessage);
                        if (storeQueueSelection >= storeQueueCount) storeQueueSelection = storeQueueCount > 0 ? storeQueueCount - 1 : 0;
                    }
                    else std::snprintf(storeMessage, sizeof(storeMessage), "Download queue is empty");
                }
                if (pressed & KEY_B) { storeView = 0; storeMenuSelection = 2; }
            }
            return app;
        }
        if (app == Launcher::App::Help)
        {
            if ((pressed & (KEY_LEFT | KEY_L)) && helpSection > 0) --helpSection;
            if ((pressed & (KEY_RIGHT | KEY_R)) && helpSection < 10) ++helpSection;
            if (touchPressed && touch.py >= 196 && touch.py < 213)
            {
                const int page = (static_cast<int>(touch.px) - 125) / 6;
                if (page >= 0 && page < 11) helpSection = page;
            }
        }
        if ((pressed & KEY_B && !UI::PopupVisible()) ||
            (touchPressed && touch.py >= 220 && touch.px < 160 && !UI::PopupVisible()))
        {
            if (app == Launcher::App::Music)
            {
                if (musicScanActive)
                    CancelMusicScan();
                StopWav();
                AudioDecoder::Stop();
                musicPaused = false;
                musicCurrentPath[0] = 0;
                musicQueueOpen = false;
            }
            return Launcher::App::Count;
        }
        return app;
    }

    bool HandleMusicAudioPopupInput(u32 pressed)
    {
        if (musicAudioPrompt == MusicAudioPrompt::None) return false;
        if (pressed & KEY_B)
        {
            const bool wasDumpGuide = musicAudioPrompt == MusicAudioPrompt::DumpGuide;
            musicAudioPrompt = MusicAudioPrompt::None;
            if (wasDumpGuide && AudioBackend::FirmwareDumpExists() &&
                AudioBackend::GetMode() == AudioBackend::Mode::Disabled)
            {
                AudioBackend::SetMode(AudioBackend::Mode::FirmwareDump);
                if (AudioBackend::Initialize())
                    UI::DismissPopup();
                else
                    UI::ShowPopup("DSP setup failed",
                        "The DSP dump was found but could not be initialized. Check sdmc:/3ds/dspfirm.cdc and audio settings.");
                return true;
            }
            return false;
        }
        if (musicAudioPrompt == MusicAudioPrompt::Setup && (pressed & KEY_X))
        {
            if (AudioBackend::FirmwareDumpExists())
            {
                StopWav();
                AudioDecoder::Stop();
                AudioBackend::Shutdown();
                AudioBackend::SetMode(AudioBackend::Mode::FirmwareDump);
                musicAudioPrompt = MusicAudioPrompt::None;
                if (!AudioBackend::Initialize())
                    UI::ShowPopup("DSP setup failed", "The DSP dump could not be initialized. Check sdmc:/3ds/dspfirm.cdc and audio settings.");
                else
                {
                    UI::DismissPopup();
                    if (musicPendingPath[0])
                    {
                        char pending[sizeof(musicPendingPath)] = {};
                        std::snprintf(pending, sizeof(pending), "%s", musicPendingPath);
                        musicPendingPath[0] = 0;
                        PlayMusicPath(pending);
                    }
                }
            }
            else
            {
                musicAudioPrompt = MusicAudioPrompt::DumpGuide;
                UI::ShowPopup("Dump DSP firmware",
                    "Open the Rosalina menu with L + Down + SELECT. Choose Miscellaneous options, then Dump DSP firmware.\n\nThe file should be sdmc:/3ds/dspfirm.cdc. Return to Music after dumping it.\n\nB: Close");
            }
            return true;
        }
        if ((musicAudioPrompt == MusicAudioPrompt::Setup ||
             musicAudioPrompt == MusicAudioPrompt::OpenDspRequired) && (pressed & KEY_A))
        {
            if (!AudioBackend::OpenDSPSupported())
            {
                musicAudioPrompt = MusicAudioPrompt::None;
                UI::ShowPopup("OpenDSP unavailable",
                    "OpenDSP is currently supported only on New 3DS. This Original 3DS must use a DSP firmware dump for WAV, BCSTM, and M4A AAC-LC. MP3, Ogg, and other OpenDSP-only formats cannot play here.");
                return true;
            }
            StopWav();
            AudioDecoder::Stop();
            AudioBackend::Shutdown();
            AudioBackend::SetMode(AudioBackend::Mode::OpenDSP);
            musicAudioPrompt = MusicAudioPrompt::None;
            if (!AudioBackend::Initialize())
            {
                UI::ShowPopup("OpenDSP setup failed",
                    "OpenDSP could not initialize. Check the audio mode in Settings.");
                return true;
            }
            UI::DismissPopup();
            if (musicPendingPath[0])
            {
                char pending[sizeof(musicPendingPath)] = {};
                std::snprintf(pending, sizeof(pending), "%s", musicPendingPath);
                musicPendingPath[0] = 0;
                PlayMusicPath(pending);
            }
            return true;
        }
        return false;
    }

    void UpdateThemeMusic(bool inModule, u8 activeModule)
    {
        SyncImportedThemeMusic(inModule, activeModule);
    }

    void UpdateAudio()
    {
        AudioDecoder::Update();
    }

    void Shutdown()
    {
        aptSetHomeAllowed(true);
        StopWav();
        AudioDecoder::Shutdown();
        std::free(entries);
        entries = nullptr;
        entryCapacity = 0;
        entryCount = 0;
    }

    bool InstallDownloadedUpdate()
    {
        const char* path = Settings::UpdateFilePath();
        if (!path || !path[0])
            return false;
        return InstallCia(path);
    }

    bool IsInstallActive()
    {
        return installActive;
    }
}
