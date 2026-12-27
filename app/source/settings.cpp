#include "settings.hpp"
#include "ui.hpp"
#include "network.hpp"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <sys/stat.h>
#include <3ds/services/httpc.h>

namespace
{
    constexpr const char* SETTINGS_PATH = "sdmc:/3ds/3DSML/settings.cfg";
    constexpr u32 SETTINGS_MAGIC = 0x334D4C53;
    constexpr u8 SETTINGS_VERSION = 6;
    constexpr const char* RELEASES_URL =
        "https://api.github.com/repos/ByteOSDev/3DSML/releases?per_page=10";
    constexpr const char* LATEST_STABLE_URL =
        "https://api.github.com/repos/ByteOSDev/3DSML/releases/latest";
    constexpr const char* CURRENT_VERSION = THREEDSML_VERSION;
    // Avoid combining a 16 KiB transfer buffer with nested CA-loader frames
    // on the limited 3DS application stack.
    static u8 updateDownloadBuffer[16 * 1024] = {};
    struct DiskState
    {
        u32 magic;
        u8 version;
        u8 theme;
        u8 animations;
        u8 lastApp;
        u8 updatePrereleases;
        u8 autoCheckUpdates;
        u8 layout;
        u8 gridRows;
        u8 iconSpacing;
        u8 moduleThemes[9];
    };
    struct LegacyDiskStateV5
    {
        u32 magic; u8 version; u8 theme; u8 animations; u8 lastApp;
        u8 updatePrereleases; u8 autoCheckUpdates; u8 layout; u8 gridRows; u8 iconSpacing;
    };
    struct LegacyDiskStateV4
    {
        u32 magic;
        u8 version;
        u8 theme;
        u8 animations;
        u8 lastApp;
        u8 updatePrereleases;
        u8 autoCheckUpdates;
        u8 layout;
        u8 gridRows;
    };
    struct LegacyDiskStateV3
    {
        u32 magic;
        u8 version;
        u8 theme;
        u8 animations;
        u8 lastApp;
        u8 updatePrereleases;
        u8 autoCheckUpdates;
    };
    struct LegacyDiskStateV2
    {
        u32 magic;
        u8 version;
        u8 theme;
        u8 animations;
        u8 lastApp;
        u8 updatePrereleases;
    };
    struct LegacyDiskStateV1
    {
        u32 magic;
        u8 version;
        u8 theme;
        u8 animations;
        u8 lastApp;
    };
    Settings::State state = { Settings::Theme::Warm, Settings::Layout::Regular, 3, 12, true, 0, false, true, {255,255,255,255,255,255,255,255,255}, 0 };
    char updateMessage[256] = "Not checked";
    char latestTag[32] = {};
    bool updateAvailable = false;

}

namespace Settings
{
    void Load()
    {
        state = { Theme::Warm, Layout::Regular, 3, 12, true, 0, false, true, {255,255,255,255,255,255,255,255,255}, 0 };
        FILE* file = std::fopen(SETTINGS_PATH, "rb");
        if (!file)
            return;

        std::fseek(file, 0, SEEK_END);
        const long fileSize = std::ftell(file);
        std::rewind(file);
        DiskState disk = {};
        if (fileSize == static_cast<long>(sizeof(disk)) &&
            std::fread(&disk, sizeof(disk), 1, file) == 1 &&
            disk.magic == SETTINGS_MAGIC && disk.version == SETTINGS_VERSION)
        {
            if (disk.theme < static_cast<unsigned char>(Theme::Count))
                state.theme = static_cast<Theme>(disk.theme);
            state.animations = disk.animations != 0;
            state.lastApp = disk.lastApp < 8 ? disk.lastApp : 0;
            state.updatePrereleases = disk.updatePrereleases != 0;
            state.autoCheckUpdates = disk.autoCheckUpdates != 0;
            if (disk.layout < static_cast<unsigned char>(Layout::Count))
                state.layout = static_cast<Layout>(disk.layout);
            state.gridRows = disk.gridRows >= 1 && disk.gridRows <= 3 ? disk.gridRows : 3;
            state.iconSpacing = disk.iconSpacing == 8 || disk.iconSpacing == 16 ? disk.iconSpacing : 12;
            for (unsigned i = 0; i < 9; ++i) state.moduleThemes[i] = disk.moduleThemes[i] < static_cast<u8>(Theme::Count) || disk.moduleThemes[i] == 255 ? disk.moduleThemes[i] : 255;
        }
        else
        {
            std::rewind(file);
            LegacyDiskStateV5 legacyV5 = {};
            if (fileSize == static_cast<long>(sizeof(legacyV5)) && std::fread(&legacyV5, sizeof(legacyV5), 1, file) == 1 && legacyV5.magic == SETTINGS_MAGIC && legacyV5.version == 5)
            {
                if (legacyV5.theme < static_cast<u8>(Theme::Count)) state.theme = static_cast<Theme>(legacyV5.theme);
                state.animations = legacyV5.animations != 0; state.lastApp = legacyV5.lastApp < 8 ? legacyV5.lastApp : 0;
                state.updatePrereleases = legacyV5.updatePrereleases != 0; state.autoCheckUpdates = legacyV5.autoCheckUpdates != 0;
                if (legacyV5.layout < static_cast<u8>(Layout::Count)) state.layout = static_cast<Layout>(legacyV5.layout);
                state.gridRows = legacyV5.gridRows >= 1 && legacyV5.gridRows <= 3 ? legacyV5.gridRows : 3;
                state.iconSpacing = legacyV5.iconSpacing == 8 || legacyV5.iconSpacing == 16 ? legacyV5.iconSpacing : 12;
            }
            else std::rewind(file);
            LegacyDiskStateV4 legacyV4 = {};
            if (fileSize == static_cast<long>(sizeof(legacyV4)) &&
                std::fread(&legacyV4, sizeof(legacyV4), 1, file) == 1 &&
                legacyV4.magic == SETTINGS_MAGIC && legacyV4.version == 4)
            {
                if (legacyV4.theme < static_cast<unsigned char>(Theme::Count))
                    state.theme = static_cast<Theme>(legacyV4.theme);
                state.animations = legacyV4.animations != 0;
                state.lastApp = legacyV4.lastApp < 8 ? legacyV4.lastApp : 0;
                state.updatePrereleases = legacyV4.updatePrereleases != 0;
                state.autoCheckUpdates = legacyV4.autoCheckUpdates != 0;
                if (legacyV4.layout < static_cast<unsigned char>(Layout::Count))
                    state.layout = static_cast<Layout>(legacyV4.layout);
                state.gridRows = legacyV4.gridRows >= 1 && legacyV4.gridRows <= 3 ? legacyV4.gridRows : 3;
            }
            else
                std::rewind(file);
            LegacyDiskStateV3 legacyV3 = {};
            if (fileSize == static_cast<long>(sizeof(legacyV3)) &&
                std::fread(&legacyV3, sizeof(legacyV3), 1, file) == 1 &&
                legacyV3.magic == SETTINGS_MAGIC && legacyV3.version == 3)
            {
                if (legacyV3.theme < static_cast<unsigned char>(Theme::Count))
                    state.theme = static_cast<Theme>(legacyV3.theme);
                state.animations = legacyV3.animations != 0;
                state.lastApp = legacyV3.lastApp < 8 ? legacyV3.lastApp : 0;
                state.updatePrereleases = legacyV3.updatePrereleases != 0;
                state.autoCheckUpdates = legacyV3.autoCheckUpdates != 0;
            }
            else
                std::rewind(file);
            LegacyDiskStateV2 legacyV2 = {};
            if (fileSize == static_cast<long>(sizeof(legacyV2)) &&
                std::fread(&legacyV2, sizeof(legacyV2), 1, file) == 1 &&
                legacyV2.magic == SETTINGS_MAGIC && legacyV2.version == 2)
            {
                if (legacyV2.theme < static_cast<unsigned char>(Theme::Count))
                    state.theme = static_cast<Theme>(legacyV2.theme);
                state.animations = legacyV2.animations != 0;
                state.lastApp = legacyV2.lastApp < 8 ? legacyV2.lastApp : 0;
                state.updatePrereleases = legacyV2.updatePrereleases != 0;
            }
            else
                std::rewind(file);
            LegacyDiskStateV1 legacyDisk = {};
            if (fileSize == static_cast<long>(sizeof(legacyDisk)) &&
                std::fread(&legacyDisk, sizeof(legacyDisk), 1, file) == 1 &&
                legacyDisk.magic == SETTINGS_MAGIC && legacyDisk.version == 1)
            {
                if (legacyDisk.theme < static_cast<unsigned char>(Theme::Count))
                    state.theme = static_cast<Theme>(legacyDisk.theme);
                state.animations = legacyDisk.animations != 0;
                state.lastApp = legacyDisk.lastApp < 8 ? legacyDisk.lastApp : 0;
            }
            // Read the three-byte format used by v0.2.0-dev.1/dev.2.
            else
                std::rewind(file);
            unsigned char legacy[3] = {};
            if (fileSize == static_cast<long>(sizeof(legacy)) &&
                std::fread(legacy, sizeof(legacy), 1, file) == 1)
            {
                if (legacy[0] < static_cast<unsigned char>(Theme::Count))
                    state.theme = static_cast<Theme>(legacy[0]);
                state.animations = legacy[1] != 0;
                state.lastApp = legacy[2] < 9 ? legacy[2] : 0;
            }
        }
        std::fclose(file);
    }

    void Save()
    {
        // The directory is created by the user-facing settings flow only once.
        // mkdir is safe here and avoids requiring a separate installer step.
        mkdir("sdmc:/3ds", 0777);
        mkdir("sdmc:/3ds/3DSML", 0777);
        FILE* file = std::fopen(SETTINGS_PATH, "wb");
        if (!file)
            return;

        const DiskState disk = {
            SETTINGS_MAGIC,
            SETTINGS_VERSION,
            static_cast<unsigned char>(state.theme),
            static_cast<unsigned char>(state.animations ? 1 : 0),
            state.lastApp,
            static_cast<unsigned char>(state.updatePrereleases ? 1 : 0),
            static_cast<unsigned char>(state.autoCheckUpdates ? 1 : 0),
            static_cast<unsigned char>(state.layout),
            state.gridRows,
            state.iconSpacing,
            { state.moduleThemes[0], state.moduleThemes[1], state.moduleThemes[2], state.moduleThemes[3], state.moduleThemes[4], state.moduleThemes[5], state.moduleThemes[6], state.moduleThemes[7], state.moduleThemes[8] }
        };
        if (std::fwrite(&disk, sizeof(disk), 1, file) != 1)
        {
            std::fclose(file);
            return;
        }
        std::fclose(file);
    }

    const State& Current()
    {
        return state;
    }

    Theme NextTheme()
    {
        state.theme = static_cast<Theme>((static_cast<unsigned>(state.theme) + 1) %
            static_cast<unsigned>(Theme::Count));
        return state.theme;
    }

    Theme PreviousTheme()
    {
        const unsigned count = static_cast<unsigned>(Theme::Count);
        state.theme = static_cast<Theme>((static_cast<unsigned>(state.theme) + count - 1) % count);
        return state.theme;
    }

    const char* ThemeName()
    {
        switch (state.theme)
        {
            case Theme::Midnight: return "Midnight";
            case Theme::Mint: return "Mint";
            case Theme::Ocean: return "Ocean";
            case Theme::Sunset: return "Sunset";
            case Theme::Mono: return "Monochrome";
            case Theme::Lavender: return "Lavender";
            case Theme::Forest: return "Forest";
            default: return "Warm";
        }
    }

    Layout NextLayout()
    {
        state.layout = static_cast<Layout>((static_cast<unsigned>(state.layout) + 1) % static_cast<unsigned>(Layout::Count));
        return state.layout;
    }

    const char* LayoutName()
    {
        switch (state.layout)
        {
            case Layout::List: return "List";
            case Layout::Grid: return "Grid";
            default: return "Regular";
        }
    }

    void SetLayout(Layout layout)
    {
        if (static_cast<unsigned>(layout) < static_cast<unsigned>(Layout::Count)) state.layout = layout;
    }

    void SetGridRows(u8 rows)
    {
        state.gridRows = rows < 1 ? 1 : rows > 3 ? 3 : rows;
    }

    void SetIconSpacing(u8 spacing)
    {
        state.iconSpacing = spacing <= 8 ? 8 : spacing >= 16 ? 16 : 12;
    }

    void SetAnimations(bool enabled)
    {
        state.animations = enabled;
    }

    void SetLastApp(u8 app)
    {
        state.lastApp = app < 8 ? app : 0;
    }

    void SetActiveModule(u8 module) { state.activeModule = module < 9 ? module : 0; }
    Theme ThemeForModule(u8 module) { return module < 9 && state.moduleThemes[module] != 255 ? static_cast<Theme>(state.moduleThemes[module]) : state.theme; }
    void SetModuleTheme(u8 module, Theme theme) { if (module < 9 && static_cast<u8>(theme) < static_cast<u8>(Theme::Count)) { state.moduleThemes[module] = static_cast<u8>(theme); Save(); } }
    void ClearModuleTheme(u8 module) { if (module < 9) { state.moduleThemes[module] = 255; Save(); } }
    const char* ThemeLabel(Theme theme)
    {
        switch (theme)
        {
            case Theme::Midnight: return "Midnight";
            case Theme::Mint: return "Mint";
            case Theme::Ocean: return "Ocean";
            case Theme::Sunset: return "Sunset";
            case Theme::Mono: return "Monochrome";
            case Theme::Lavender: return "Lavender";
            case Theme::Forest: return "Forest";
            default: return "Warm";
        }
    }

    void Reset()
    {
        state = { Theme::Warm, Layout::Regular, 3, 12, true, 0, false, true, {255,255,255,255,255,255,255,255,255}, 0 };
        Save();
    }

    const char* UpdateChannelName()
    {
        return state.updatePrereleases ? "All builds" : "Stable only";
    }

    void ToggleUpdateChannel()
    {
        state.updatePrereleases = !state.updatePrereleases;
        Save();
    }

    void ToggleAutoCheckUpdates()
    {
        state.autoCheckUpdates = !state.autoCheckUpdates;
        Save();
    }

    static Result OpenGithubRequest(httpcContext* context, const char* url, u32* status,
        bool* contextOpen)
    {
        if (contextOpen)
            *contextOpen = false;
        Result result = httpcOpenContext(context, HTTPC_METHOD_GET, url, 1);
        if (R_SUCCEEDED(result) && contextOpen)
            *contextOpen = true;
        if (R_SUCCEEDED(result))
            result = Network::AddTrustedCertificates(context);
        if (R_SUCCEEDED(result))
            result = httpcSetKeepAlive(context, HTTPC_KEEPALIVE_ENABLED);
        if (R_SUCCEEDED(result))
            result = httpcAddRequestHeaderField(context, "User-Agent", "3DSML");
        if (R_SUCCEEDED(result))
            result = httpcAddRequestHeaderField(context, "Accept", "application/vnd.github+json");
        if (R_SUCCEEDED(result))
            result = httpcBeginRequest(context);
        if (R_SUCCEEDED(result) && status)
            result = httpcGetResponseStatusCodeTimeout(context, status,
                static_cast<u64>(20) * 1000000000ULL);
        return result;
    }

    static void DrawUpdateProgress(u32 downloaded, u32 total)
    {
        const UI::Palette& colors = UI::Colors();
        const float stereoDepth = osGet3DSliderState() * 1.5f;
        gfxSet3D(stereoDepth > 0.0f);
        UI::BeginFrame();
        C2D_TargetClear(UI::TopTarget(), colors.background);
        C2D_TargetClear(UI::TopRightTarget(), colors.background);
        C2D_SceneBegin(UI::TopTarget());
        UI::SetStereoOffset(-stereoDepth);
        UI::DrawStatusBar();
        UI::DrawText("3DSML update", 18, 52, 0.82f, colors.ink);
        UI::DrawText("Downloading update package", 18, 91, 0.48f, colors.muted);
        C2D_SceneBegin(UI::TopRightTarget());
        UI::SetStereoOffset(stereoDepth);
        UI::DrawStatusBar();
        UI::DrawText("3DSML update", 18, 52, 0.82f, colors.ink);
        UI::DrawText("Downloading update package", 18, 91, 0.48f, colors.muted);
        C2D_TargetClear(UI::BottomTarget(), colors.background);
        C2D_SceneBegin(UI::BottomTarget());
        UI::SetStereoOffset(0.0f);
        UI::FillRect(18, 82, 284, 16, colors.line);
        float fraction = total ? static_cast<float>(downloaded) /
            static_cast<float>(total) : 0.0f;
        if (fraction < 0.0f) fraction = 0.0f;
        if (fraction > 1.0f) fraction = 1.0f;
        UI::FillRect(18, 82, 284.0f * fraction, 16, colors.accent);
        char progress[64] = {};
        if (total)
            std::snprintf(progress, sizeof(progress), "%lu / %lu KB",
                static_cast<unsigned long>(downloaded / 1024),
                static_cast<unsigned long>(total / 1024));
        else
            std::snprintf(progress, sizeof(progress), "%lu KB",
                static_cast<unsigned long>(downloaded / 1024));
        UI::DrawCenteredText(progress, 160, 116, 0.46f, colors.ink);
        UI::DrawText("Please keep the system awake.", 18, 158, 0.38f, colors.muted);
        UI::SetStereoOffset(0.0f);
        UI::EndFrame();
    }

    static bool ReadReleases(char* response, unsigned capacity, const char* url)
    {
        if (R_FAILED(httpcInit(0)))
        {
            std::snprintf(updateMessage, sizeof(updateMessage), "HTTP service unavailable");
            return false;
        }
        httpcContext context = {};
        bool contextOpen = false;
        u32 status = 0;
        Result result = OpenGithubRequest(&context, url, &status, &contextOpen);
        u32 contentSize = 0;
        if (R_SUCCEEDED(result) && status == 200)
            result = httpcGetDownloadSizeState(&context, nullptr, &contentSize);
        if (contentSize >= capacity && contentSize != 0)
        {
            if (contextOpen)
                httpcCloseContext(&context);
            httpcExit();
            std::snprintf(updateMessage, sizeof(updateMessage), "GitHub release list exceeds size limit");
            return false;
        }
        u32 downloaded = 0;
        unsigned emptyReads = 0;
        while (R_SUCCEEDED(result) && status == 200 && downloaded < capacity - 1)
        {
            u32 read = 0;
            const u32 requestSize = (capacity - 1 - downloaded) < 0x1000 ?
                capacity - 1 - downloaded : 0x1000;
            result = httpcDownloadData(&context,
                reinterpret_cast<u8*>(response + downloaded), requestSize, &read);
            downloaded += read;
            if (R_FAILED(result) && result !=
                static_cast<Result>(HTTPC_RESULTCODE_DOWNLOADPENDING))
                break;
            if (result == static_cast<Result>(HTTPC_RESULTCODE_DOWNLOADPENDING))
            {
                if (read == 0)
                {
                    if (++emptyReads > 2000)
                        break;
                    svcSleepThread(10000000);
                }
                else
                    emptyReads = 0;
                continue;
            }
            if (read == 0 || R_SUCCEEDED(result))
                break;
        }
        response[downloaded < capacity ? downloaded : capacity - 1] = '\0';
        if (contextOpen)
            httpcCloseContext(&context);
        httpcExit();
        if (R_FAILED(result))
        {
            if (static_cast<u32>(result) == 0xDBA0A03C ||
                static_cast<u32>(result) == 0xD8A0A03C)
                {
                    Network::FormatCertificateLoadDiagnostics(updateMessage,
                        sizeof(updateMessage), result);
                }
            else
                std::snprintf(updateMessage, sizeof(updateMessage),
                    "GitHub request failed: 0x%08lX", static_cast<unsigned long>(result));
            return false;
        }
        if (status != 200)
        {
            std::snprintf(updateMessage, sizeof(updateMessage),
                "GitHub HTTP status: %lu", static_cast<unsigned long>(status));
            return false;
        }
        if (downloaded == 0)
        {
            std::snprintf(updateMessage, sizeof(updateMessage), "GitHub returned no data");
            return false;
        }
        if (downloaded >= capacity - 1)
        {
            std::snprintf(updateMessage, sizeof(updateMessage), "GitHub release list was truncated");
            return false;
        }
        return true;
    }

    static bool FindRelease(const char* response, char* tag, unsigned tagCapacity)
    {
        const char* cursor = response;
        while ((cursor = std::strstr(cursor, "\"tag_name\"")) != nullptr)
        {
            const char* colon = std::strchr(cursor, ':');
            if (!colon)
                return false;
            const char* value = colon + 1;
            while (*value == ' ' || *value == '\t' || *value == '\r' || *value == '\n')
                ++value;
            if (*value != '"')
            {
                cursor = colon + 1;
                continue;
            }
            const char* end = std::strchr(value + 1, '"');
            if (!end)
                return false;

            const char* prereleaseKey = std::strstr(end, "\"prerelease\"");
            bool prerelease = false;
            if (prereleaseKey)
            {
                const char* prereleaseColon = std::strchr(prereleaseKey, ':');
                if (prereleaseColon)
                {
                    const char* prereleaseValue = prereleaseColon + 1;
                    while (*prereleaseValue == ' ' || *prereleaseValue == '\t' ||
                        *prereleaseValue == '\r' || *prereleaseValue == '\n')
                        ++prereleaseValue;
                    prerelease = std::strncmp(prereleaseValue, "true", 4) == 0;
                }
            }

            if (state.updatePrereleases || !prerelease)
            {
                const size_t length = static_cast<size_t>(end - (value + 1));
                const size_t copy = length < tagCapacity - 1 ? length : tagCapacity - 1;
                std::memcpy(tag, value + 1, copy);
                tag[copy] = '\0';
                return copy > 0;
            }
            cursor = end + 1;
        }
        return false;
    }

    // Accept both the conventional SemVer-style tags (v0.3.0-beta.2)
    // and the compact project tags (b0.3_2). The compact form omits the
    // patch number, so b0.3_2 is normalized to 0.3.0-beta.2.
    static bool NormalizeVersion(const char* input, char* output, size_t capacity)
    {
        if (!input || !*input || !output || capacity == 0)
            return false;

        if (input[0] == 'b')
        {
            unsigned major = 0, minor = 0, patch = 0, beta = 0;
            int consumed = 0;
            if (std::sscanf(input, "b%u.%u_%u%n", &major, &minor, &beta, &consumed) == 3 &&
                input[consumed] == '\0')
            {
                std::snprintf(output, capacity, "%u.%u.0-beta.%u", major, minor, beta);
                return true;
            }
            consumed = 0;
            if (std::sscanf(input, "b%u.%u.%u_%u%n", &major, &minor, &patch, &beta,
                &consumed) == 4 && input[consumed] == '\0')
            {
                std::snprintf(output, capacity, "%u.%u.%u-beta.%u",
                    major, minor, patch, beta);
                return true;
            }
            return false;
        }

        if (input[0] == 'v')
            ++input;
        const int written = std::snprintf(output, capacity, "%s", input);
        return written > 0 && static_cast<size_t>(written) < capacity;
    }

    static int CompareVersions(const char* left, const char* right)
    {
        unsigned leftMajor = 0, leftMinor = 0, leftPatch = 0, leftBeta = 0;
        unsigned rightMajor = 0, rightMinor = 0, rightPatch = 0, rightBeta = 0;
        int leftConsumed = 0, rightConsumed = 0;
        const bool leftPre = std::sscanf(left, "%u.%u.%u-beta.%u%n",
            &leftMajor, &leftMinor, &leftPatch, &leftBeta, &leftConsumed) == 4 &&
            left[leftConsumed] == '\0';
        const bool rightPre = std::sscanf(right, "%u.%u.%u-beta.%u%n",
            &rightMajor, &rightMinor, &rightPatch, &rightBeta, &rightConsumed) == 4 &&
            right[rightConsumed] == '\0';
        if (!leftPre && (std::sscanf(left, "%u.%u.%u%n",
            &leftMajor, &leftMinor, &leftPatch, &leftConsumed) != 3 ||
            left[leftConsumed] != '\0'))
            return std::strcmp(left, right) == 0 ? 0 : 1;
        if (!rightPre && (std::sscanf(right, "%u.%u.%u%n",
            &rightMajor, &rightMinor, &rightPatch, &rightConsumed) != 3 ||
            right[rightConsumed] != '\0'))
            return std::strcmp(left, right) == 0 ? 0 : 1;
        if (leftMajor != rightMajor) return leftMajor > rightMajor ? 1 : -1;
        if (leftMinor != rightMinor) return leftMinor > rightMinor ? 1 : -1;
        if (leftPatch != rightPatch) return leftPatch > rightPatch ? 1 : -1;
        if (leftPre != rightPre) return leftPre ? -1 : 1;
        if (leftPre && leftBeta != rightBeta) return leftBeta > rightBeta ? 1 : -1;
        return 0;
    }

    bool CheckForUpdates()
    {
        static char response[65536] = {};
        std::memset(response, 0, sizeof(response));
        std::memset(latestTag, 0, sizeof(latestTag));
        updateAvailable = false;
        if (!ReadReleases(response, sizeof(response), state.updatePrereleases ? RELEASES_URL : LATEST_STABLE_URL))
            return false;
        if (!FindRelease(response, latestTag, sizeof(latestTag)))
        {
            std::snprintf(updateMessage, sizeof(updateMessage), state.updatePrereleases ?
                "No GitHub releases found" : "No stable release found");
            return false;
        }
        char normalizedLatest[48] = {};
        char normalizedCurrent[48] = {};
        const bool latestParsed = NormalizeVersion(latestTag, normalizedLatest,
            sizeof(normalizedLatest));
        const bool currentParsed = NormalizeVersion(CURRENT_VERSION, normalizedCurrent,
            sizeof(normalizedCurrent));
        int versionComparison = 0;
        if (latestParsed && currentParsed)
        {
            versionComparison = CompareVersions(normalizedLatest, normalizedCurrent);
            updateAvailable = versionComparison > 0;
        }
        else
        {
            char currentTag[40] = {};
            std::snprintf(currentTag, sizeof(currentTag), "v%s", CURRENT_VERSION);
            updateAvailable = std::strcmp(latestTag, currentTag) != 0 &&
                std::strcmp(latestTag, CURRENT_VERSION) != 0;
        }
        if (!updateAvailable && versionComparison < 0)
            std::snprintf(updateMessage, sizeof(updateMessage),
                "Current build is newer than selected channel");
        else if (!updateAvailable)
            std::snprintf(updateMessage, sizeof(updateMessage),
                "Latest: %s (current)", latestTag);
        else
            std::snprintf(updateMessage, sizeof(updateMessage), "Available: %s", latestTag);
        return true;
    }

    bool UpdateAvailable()
    {
        return updateAvailable;
    }

    bool DownloadLatestUpdate()
    {
        if (latestTag[0] == '\0' && !CheckForUpdates())
            return false;

        mkdir("sdmc:/3ds/3DSML", 0777);
        mkdir("sdmc:/3ds/3DSML/updates", 0777);
        char url[192] = {};
        char path[192] = {};
        char temporaryPath[208] = {};
        char assetVersion[32] = {};
        std::snprintf(assetVersion, sizeof(assetVersion), "%s", latestTag);
        for (char* cursor = assetVersion; *cursor; ++cursor)
            if (*cursor == '_')
                *cursor = '-';
        std::snprintf(url, sizeof(url),
            "https://github.com/ByteOSDev/3DSML/releases/download/%s/3DSML_%s.cia",
            latestTag, assetVersion);
        std::snprintf(path, sizeof(path), "sdmc:/3ds/3DSML/updates/3DSML-%s.cia", latestTag);
        std::snprintf(temporaryPath, sizeof(temporaryPath), "%s.part", path);

        const Result initResult = httpcInit(0);
        if (R_FAILED(initResult))
        {
            std::snprintf(updateMessage, sizeof(updateMessage),
                "HTTP init failed: 0x%08lX", static_cast<unsigned long>(initResult));
            return false;
        }

        httpcContext context = {};
        u32 status = 0;
        bool contextOpen = false;
        Result result = OpenGithubRequest(&context, url, &status, &contextOpen);
        for (int redirectCount = 0; R_SUCCEEDED(result) &&
            status >= 300 && status < 400 && redirectCount < 3; ++redirectCount)
        {
            char redirect[512] = {};
            if (R_FAILED(httpcGetResponseHeader(&context, "Location",
                redirect, sizeof(redirect))) ||
                std::strncmp(redirect, "https://", 8) != 0)
            {
                result = -1;
                break;
            }
            if (contextOpen)
                httpcCloseContext(&context);
            context = {};
            contextOpen = false;
            status = 0;
            result = OpenGithubRequest(&context, redirect, &status, &contextOpen);
        }

        constexpr u32 MAX_UPDATE_SIZE = 8 * 1024 * 1024;
        u32 contentSize = 0;
        if (R_SUCCEEDED(result) && status == 200)
            result = httpcGetDownloadSizeState(&context, nullptr, &contentSize);
        if (contentSize > MAX_UPDATE_SIZE)
        {
            std::snprintf(updateMessage, sizeof(updateMessage),
                "Update exceeds 8 MB safety limit");
            if (contextOpen)
                httpcCloseContext(&context);
            httpcExit();
            return false;
        }

        FILE* file = (R_SUCCEEDED(result) && status == 200) ?
            std::fopen(temporaryPath, "wb") : nullptr;
        u8* buffer = updateDownloadBuffer;
        u32 downloaded = 0;
        bool writeFailed = false;
        if (R_SUCCEEDED(result) && status == 200 && !file)
            writeFailed = true;
        unsigned emptyReads = 0;
        while (file && downloaded < MAX_UPDATE_SIZE)
        {
            u32 read = 0;
            result = httpcDownloadData(&context, buffer, sizeof(updateDownloadBuffer), &read);
            if (read)
            {
                emptyReads = 0;
                if (std::fwrite(buffer, 1, read, file) != read)
                {
                    writeFailed = true;
                    break;
                }
                downloaded += read;
                DrawUpdateProgress(downloaded, contentSize);
            }
            if (R_FAILED(result) &&
                result != static_cast<Result>(HTTPC_RESULTCODE_DOWNLOADPENDING))
                break;
            if (result == static_cast<Result>(HTTPC_RESULTCODE_DOWNLOADPENDING))
            {
                if (read == 0)
                {
                    if (++emptyReads > 2000)
                        break;
                    svcSleepThread(10000000);
                }
                continue;
            }
            if (read == 0 || R_SUCCEEDED(result))
                break;
        }

        if (file && std::fclose(file) != 0)
            writeFailed = true;
        if (contextOpen)
            httpcCloseContext(&context);
        httpcExit();

        bool success = !writeFailed && downloaded > 0 &&
            downloaded < MAX_UPDATE_SIZE && R_SUCCEEDED(result) &&
            (contentSize == 0 || downloaded == contentSize);
        if (success)
        {
            std::remove(path);
            success = std::rename(temporaryPath, path) == 0;
        }
        if (!success)
            std::remove(temporaryPath);

        if (success)
            std::snprintf(updateMessage, sizeof(updateMessage),
                "CIA downloaded to updates folder");
        else if (writeFailed)
            std::snprintf(updateMessage, sizeof(updateMessage), "SD card write failed");
        else if (R_FAILED(result) &&
            result != static_cast<Result>(HTTPC_RESULTCODE_DOWNLOADPENDING))
        {
            if (static_cast<u32>(result) == 0xDBA0A03C ||
                static_cast<u32>(result) == 0xD8A0A03C)
                Network::FormatCertificateLoadDiagnostics(updateMessage,
                    sizeof(updateMessage), result);
            else
                std::snprintf(updateMessage, sizeof(updateMessage),
                    "Update request failed: 0x%08lX",
                    static_cast<unsigned long>(result));
        }
        else if (status != 200)
            std::snprintf(updateMessage, sizeof(updateMessage), "HTTP status: %lu",
                static_cast<unsigned long>(status));
        else if (downloaded >= MAX_UPDATE_SIZE)
            std::snprintf(updateMessage, sizeof(updateMessage),
                "Update exceeds 8 MB safety limit");
        else
            std::snprintf(updateMessage, sizeof(updateMessage),
                "Incomplete download; temporary file removed");
        return success;
    }

    const char* UpdateMessage()
    {
        return updateMessage;
    }

    const char* VersionName()
    {
        return CURRENT_VERSION;
    }
}
