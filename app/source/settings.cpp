#include "settings.hpp"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <sys/stat.h>
#include <3ds/services/httpc.h>

namespace
{
    constexpr const char* SETTINGS_PATH = "sdmc:/3ds/3DSML/settings.cfg";
    constexpr u32 SETTINGS_MAGIC = 0x334D4C53;
    constexpr u8 SETTINGS_VERSION = 2;
    constexpr const char* RELEASES_URL =
        "https://api.github.com/repos/ByteOSDev/3DSML/releases";
    constexpr const char* CURRENT_VERSION = THREEDSML_VERSION;
    struct DiskState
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
    Settings::State state = { Settings::Theme::Warm, true, 0, false };
    char updateMessage[96] = "Not checked";
    char latestTag[32] = {};

}

namespace Settings
{
    void Load()
    {
        state = { Theme::Warm, true, 0, false };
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
        }
        else
        {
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
                state.lastApp = legacy[2] < 8 ? legacy[2] : 0;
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
            static_cast<unsigned char>(state.updatePrereleases ? 1 : 0)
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
            default: return "Warm";
        }
    }

    void SetAnimations(bool enabled)
    {
        state.animations = enabled;
    }

    void SetLastApp(u8 app)
    {
        state.lastApp = app < 8 ? app : 0;
    }

    void Reset()
    {
        state = { Theme::Warm, true, 0, false };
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

    static Result OpenGithubRequest(httpcContext* context, const char* url, u32* status)
    {
        Result result = httpcOpenContext(context, HTTPC_METHOD_GET, url, 1);
        if (R_SUCCEEDED(result))
            result = httpcAddDefaultCert(context, SSLC_DefaultRootCert_USERTrust);
        // GitHub may serve a chain rooted in DigiCert on some edge nodes.
        // Keep certificate verification enabled while accepting both roots
        // available in the Original 3DS libctru service.
        if (R_SUCCEEDED(result))
            result = httpcAddDefaultCert(context, SSLC_DefaultRootCert_DigiCert_EV);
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

    static bool ReadReleases(char* response, unsigned capacity)
    {
        if (R_FAILED(httpcInit(0)))
        {
            std::snprintf(updateMessage, sizeof(updateMessage), "HTTP service unavailable");
            return false;
        }
        httpcContext context = {};
        u32 status = 0;
        Result result = OpenGithubRequest(&context, RELEASES_URL, &status);
        u32 downloaded = 0;
        while (R_SUCCEEDED(result) && status == 200 && downloaded < capacity - 1)
        {
            u32 read = 0;
            const u32 requestSize = (capacity - 1 - downloaded) < 0x1000 ?
                capacity - 1 - downloaded : 0x1000;
            result = httpcDownloadData(&context,
                reinterpret_cast<u8*>(response + downloaded), requestSize, &read);
            downloaded += read;
            if (read == 0)
                break;
            if (R_FAILED(result) && result !=
                static_cast<Result>(HTTPC_RESULTCODE_DOWNLOADPENDING))
                break;
            if (result == static_cast<Result>(HTTPC_RESULTCODE_DOWNLOADPENDING))
                continue;
            break;
        }
        response[downloaded < capacity ? downloaded : capacity - 1] = '\0';
        httpcCloseContext(&context);
        httpcExit();
        if (R_FAILED(result))
        {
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
            while (*value == ' ' || *value == '\\t' || *value == '\\r' || *value == '\\n')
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
                    while (*prereleaseValue == ' ' || *prereleaseValue == '\\t' ||
                        *prereleaseValue == '\\r' || *prereleaseValue == '\\n')
                        ++prereleaseValue;
                    prerelease = std::strncmp(prereleaseValue, "true", 4) == 0;
                }
            }

            if (state.updatePrereleases || !prerelease)
            {
                const size_t length = static_cast<size_t>(end - (value + 1));
                const size_t copy = length < tagCapacity - 1 ? length : tagCapacity - 1;
                std::memcpy(tag, value + 1, copy);
                tag[copy] = '\\0';
                return copy > 0;
            }
            cursor = end + 1;
        }
        return false;
    }

    bool CheckForUpdates()
    {
        static char response[16384] = {};
        std::memset(response, 0, sizeof(response));
        std::memset(latestTag, 0, sizeof(latestTag));
        if (!ReadReleases(response, sizeof(response)))
            return false;
        if (!FindRelease(response, latestTag, sizeof(latestTag)))
        {
            std::snprintf(updateMessage, sizeof(updateMessage), state.updatePrereleases ?
                "No GitHub releases found" : "No stable release found");
            return false;
        }
        char currentTag[40] = {};
        std::snprintf(currentTag, sizeof(currentTag), "v%s", CURRENT_VERSION);
        if (std::strcmp(latestTag, currentTag) == 0 ||
            std::strcmp(latestTag, CURRENT_VERSION) == 0)
            std::snprintf(updateMessage, sizeof(updateMessage),
                "Latest: %s (current)", latestTag);
        else
            std::snprintf(updateMessage, sizeof(updateMessage), "Available: %s", latestTag);
        return true;
    }

    bool DownloadLatestUpdate()
    {
        if (latestTag[0] == '\0' && !CheckForUpdates())
            return false;
        mkdir("sdmc:/3ds/3DSML", 0777);
        mkdir("sdmc:/3ds/3DSML/updates", 0777);
        char url[192] = {};
        char path[192] = {};
        std::snprintf(url, sizeof(url),
            "https://github.com/ByteOSDev/3DSML/releases/download/%s/3DSML.cia", latestTag);
        std::snprintf(path, sizeof(path), "sdmc:/3ds/3DSML/updates/3DSML-%s.cia", latestTag);
        const Result initResult = httpcInit(0);
        if (R_FAILED(initResult))
        {
            std::snprintf(updateMessage, sizeof(updateMessage),
                "HTTP init failed: 0x%08lX", static_cast<unsigned long>(initResult));
            return false;
        }
        httpcContext context = {};
        u32 status = 0;
        Result result = OpenGithubRequest(&context, url, &status);
        // GitHub release assets redirect to an object-storage URL. Reopen the
        // redirected URL with the same libctru-compatible TLS settings.
        if (R_SUCCEEDED(result) && status >= 300 && status < 400)
        {
            char redirect[512] = {};
            if (R_SUCCEEDED(httpcGetResponseHeader(&context, "Location", redirect,
                sizeof(redirect))))
            {
                httpcCloseContext(&context);
                context = {};
                status = 0;
                result = OpenGithubRequest(&context, redirect, &status);
            }
        }
        FILE* file = R_SUCCEEDED(result) ? std::fopen(path, "wb") : nullptr;
        constexpr u32 MAX_UPDATE_SIZE = 2 * 1024 * 1024;
        u8* buffer = file ? static_cast<u8*>(std::malloc(MAX_UPDATE_SIZE)) : nullptr;
        u32 downloaded = 0;
        while (file && buffer && status == 200 && downloaded < MAX_UPDATE_SIZE)
        {
            u32 read = 0;
            const u32 requestSize = (MAX_UPDATE_SIZE - downloaded) < 0x1000 ?
                MAX_UPDATE_SIZE - downloaded : 0x1000;
            result = httpcDownloadData(&context, buffer + downloaded, requestSize, &read);
            downloaded += read;
            if (read == 0)
                break;
            if (R_FAILED(result) && result !=
                static_cast<Result>(HTTPC_RESULTCODE_DOWNLOADPENDING))
                break;
            if (result != static_cast<Result>(HTTPC_RESULTCODE_DOWNLOADPENDING))
                break;
        }
        if (file && buffer && downloaded > 0)
            std::fwrite(buffer, 1, downloaded, file);
        if (buffer)
            std::free(buffer);
        if (file)
            std::fclose(file);
        httpcCloseContext(&context);
        httpcExit();
        const bool success = R_SUCCEEDED(result) && downloaded > 0;
        if (success)
            std::snprintf(updateMessage, sizeof(updateMessage), "Downloaded CIA to updates");
        else if (R_FAILED(result))
            std::snprintf(updateMessage, sizeof(updateMessage),
                "Download failed: 0x%08lX", static_cast<unsigned long>(result));
        else if (status != 200)
            std::snprintf(updateMessage, sizeof(updateMessage), "HTTP status: %lu",
                static_cast<unsigned long>(status));
        else
            std::snprintf(updateMessage, sizeof(updateMessage), "No update data received");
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
