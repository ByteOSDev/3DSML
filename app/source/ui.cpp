#include "ui.hpp"
#include "settings.hpp"
#include "imported_theme_prefs.hpp"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <sys/stat.h>

namespace
{
    C2D_TextBuf textBuffer = nullptr;
    C3D_RenderTarget* topTarget = nullptr;
    C3D_RenderTarget* topRightTarget = nullptr;
    C3D_RenderTarget* bottomTarget = nullptr;
    bool ptmuReady = false;
    bool mcuHwcReady = false;
    int batteryPercent = -1;
    bool batteryCharging = false;
    float stereoOffset = 0.0f;
    float stereoEyeOffset = 0.0f;
    float stereoDepthMultiplier = 1.0f;
    bool popupVisible = false;
    unsigned long long uiFrame = 0;
    char popupTitle[48] = {};
    char popupMessage[2048] = {};
    unsigned popupScrollLine = 0;
    UI::Palette palette = {
        C2D_Color32(241, 237, 228, 255), C2D_Color32(255, 255, 255, 255),
        C2D_Color32(37, 43, 53, 255), C2D_Color32(116, 125, 137, 255),
        C2D_Color32(120, 101, 201, 255), C2D_Color32(89, 71, 167, 255),
        C2D_Color32(226, 222, 214, 255)
    };
    bool importedPrefsLoaded = false;
    C3D_Tex importedTopTexture = {};
    C3D_Tex importedBottomTexture = {};
    Tex3DS_SubTexture importedTopSub = {};
    Tex3DS_SubTexture importedBottomSub = {};
    bool importedTopReady = false;
    bool importedBottomReady = false;
    C3D_Tex previewTexture = {};
    Tex3DS_SubTexture previewSub = {};
    bool previewReady = false;
    char previewFolder[48] = {};
    C3D_Tex musicArtworkTexture = {};
    Tex3DS_SubTexture musicArtworkSub = {};
    bool musicArtworkReady = false;
    char musicArtworkPath[224] = {};
    char loadedThemeFolder[48] = {};
    char cachedPaletteFolder[48] = {};
    UI::Palette cachedImportedPalette = {};
    u8 cachedBaseTheme = 255;
    bool cachedImportedPaletteReady = false;

    void ReleaseImportedTextures()
    {
        if (importedTopReady) C3D_TexDelete(&importedTopTexture);
        if (importedBottomReady) C3D_TexDelete(&importedBottomTexture);
        importedTopTexture = {};
        importedBottomTexture = {};
        importedTopReady = importedBottomReady = false;
    }

    bool LoadRgb565Texture(const char* path, bool topScreen,
        C3D_Tex* texture, Tex3DS_SubTexture* sub)
    {
        FILE* file = std::fopen(path, "rb");
        if (!file) return false;
        std::fseek(file, 0, SEEK_END);
        const long length = std::ftell(file);
        std::rewind(file);
        constexpr unsigned rowHeight = 240;
        if (length <= 0 || length % (rowHeight * 2) != 0)
        {
            std::fclose(file);
            return false;
        }
        const unsigned width = static_cast<unsigned>(length / (rowHeight * 2));
        const bool squareArtwork = !topScreen && width == 240;
        const unsigned visibleWidth = squareArtwork ? 240 : (topScreen ? 400 : 320);
        if ((!squareArtwork && width != 320 && width != 412 && width != 1008) ||
            width < visibleWidth)
        {
            std::fclose(file);
            return false;
        }
        const unsigned paddedWidth = squareArtwork ? 256 : (width > 512 ? 1024 : 512);
        const size_t sourceBytes = static_cast<size_t>(width) * rowHeight * 2;
        const size_t textureBytes = static_cast<size_t>(paddedWidth) * 256 * 2;
        u16* source = static_cast<u16*>(linearAlloc(sourceBytes));
        u16* tiled = static_cast<u16*>(linearAlloc(textureBytes));
        if (!source || !tiled)
        {
            if (source) linearFree(source);
            if (tiled) linearFree(tiled);
            std::fclose(file);
            return false;
        }
        std::memset(tiled, 0, textureBytes);
        const bool readOk = std::fread(source, 1, sourceBytes, file) == sourceBytes;
        std::fclose(file);
        if (!readOk)
        {
            linearFree(source); linearFree(tiled);
            return false;
        }
        for (unsigned y = 0; y < rowHeight; ++y)
            for (unsigned x = 0; x < width; ++x)
            {
                const unsigned tile = (y / 8) * (paddedWidth / 8) + (x / 8);
                const unsigned pixel = tile * 64 + (y % 8) * 8 + (x % 8);
                tiled[pixel] = source[y * width + x];
            }
        linearFree(source);
        if (!C3D_TexInit(texture, paddedWidth, 256, GPU_RGB565))
        {
            linearFree(tiled);
            return false;
        }
        C3D_TexSetFilter(texture, GPU_NEAREST, GPU_NEAREST);
        C3D_TexUpload(texture, tiled);
        linearFree(tiled);
        const unsigned cropX = (width - visibleWidth) / 2;
        sub->left = static_cast<float>(cropX) / paddedWidth;
        sub->right = static_cast<float>(cropX + visibleWidth) / paddedWidth;
        sub->top = 0.0f;
        sub->bottom = 240.0f / 256.0f;
        sub->width = visibleWidth;
        sub->height = 240;
        return true;
    }

    void EnsureImportedTextures()
    {
        if (!importedPrefsLoaded)
        {
            ImportedThemePrefs::Load();
            importedPrefsLoaded = true;
        }
        const char* folder = ImportedThemePrefs::ForModule(Settings::Current().activeModule);
        folder = folder ? folder : "";
        if (std::strncmp(folder, loadedThemeFolder, sizeof(loadedThemeFolder)) == 0)
            return;
        ReleaseImportedTextures();
        std::snprintf(loadedThemeFolder, sizeof(loadedThemeFolder), "%.47s", folder);
        if (!*loadedThemeFolder) return;
        char path[224] = {};
        std::snprintf(path, sizeof(path),
            "sdmc:/3ds/3DSML/themes/%.47s/background_top.rgb565", loadedThemeFolder);
        importedTopReady = LoadRgb565Texture(path, true,
            &importedTopTexture, &importedTopSub);
        std::snprintf(path, sizeof(path),
            "sdmc:/3ds/3DSML/themes/%.47s/background_bottom.rgb565", loadedThemeFolder);
        importedBottomReady = LoadRgb565Texture(path, false,
            &importedBottomTexture, &importedBottomSub);
    }

    bool ParseHexColor(const char* value, u32* color)
    {
        if (!value || !color || value[0] != '#' || std::strlen(value) != 7)
            return false;
        char* end = nullptr;
        const unsigned long rgb = std::strtoul(value + 1, &end, 16);
        if (!end || *end || rgb > 0xFFFFFF)
            return false;
        *color = C2D_Color32((rgb >> 16) & 255, (rgb >> 8) & 255, rgb & 255, 255);
        return true;
    }

    void ApplyDerivedPalette(const char* folder)
    {
        char path[224] = {};
        std::snprintf(path, sizeof(path),
            "sdmc:/3ds/3DSML/themes/%.47s/background_top.rgb565", folder);
        FILE* file = std::fopen(path, "rb");
        if (!file) return;
        std::fseek(file, 0, SEEK_END);
        const long fileLength = std::ftell(file);
        std::rewind(file);
        if (fileLength <= 0 || fileLength % (240 * 2) != 0)
        {
            std::fclose(file);
            return;
        }
        const unsigned width = static_cast<unsigned>(fileLength / (240 * 2));
        const unsigned long long totalPixels =
            static_cast<unsigned long long>(width) * 240;
        const unsigned long long sampleStep =
            totalPixels > 4096 ? totalPixels / 4096 : 1;
        unsigned long red = 0, green = 0, blue = 0, count = 0;
        u16 pixels[512] = {};
        unsigned long long pixelIndex = 0;
        size_t readCount = 0;
        while ((readCount = std::fread(pixels, sizeof(u16), 512, file)) > 0)
        {
            for (size_t i = 0; i < readCount; ++i, ++pixelIndex)
            {
                if (pixelIndex % sampleStep != 0) continue;
                const u16 pixel = pixels[i];
                red += (pixel >> 11) & 31;
                green += (pixel >> 5) & 63;
                blue += pixel & 31;
                ++count;
            }
        }
        std::fclose(file);
        if (!count) return;
        const unsigned r = static_cast<unsigned>((red * 255) / (count * 31));
        const unsigned g = static_cast<unsigned>((green * 255) / (count * 63));
        const unsigned b = static_cast<unsigned>((blue * 255) / (count * 31));
        const unsigned luminance = (r * 299 + g * 587 + b * 114) / 1000;
        const bool dark = luminance < 128;
        const unsigned bgR = dark ? (r * 3 + 18) / 4 : (r * 3 + 255) / 4;
        const unsigned bgG = dark ? (g * 3 + 22) / 4 : (g * 3 + 255) / 4;
        const unsigned bgB = dark ? (b * 3 + 32) / 4 : (b * 3 + 255) / 4;
        palette.background = C2D_Color32(bgR, bgG, bgB, 255);
        palette.panel = dark ? C2D_Color32(35, 40, 52, 255) : C2D_Color32(255, 255, 255, 255);
        palette.ink = dark ? C2D_Color32(244, 246, 250, 255) : C2D_Color32(35, 39, 47, 255);
        palette.muted = dark ? C2D_Color32(170, 180, 196, 255) : C2D_Color32(108, 116, 128, 255);
        palette.accent = C2D_Color32(r, g, b, 255);
        palette.accentDark = C2D_Color32(r / 2, g / 2, b / 2, 255);
        palette.line = dark ? C2D_Color32(72, 80, 96, 255) : C2D_Color32(210, 214, 220, 255);
    }

    void ApplyImportedPalette(const char* folder)
    {
        if (!folder || !*folder) return;
        ApplyDerivedPalette(folder);
        char path[224] = {};
        std::snprintf(path, sizeof(path), "sdmc:/3ds/3DSML/themes/%.47s/theme.ini", folder);
        FILE* file = std::fopen(path, "rb");
        if (!file) return;
        char line[192] = {};
        while (std::fgets(line, sizeof(line), file))
        {
            char* equals = std::strchr(line, '=');
            if (!equals) continue;
            *equals++ = 0;
            char* end = std::strpbrk(equals, "\r\n");
            if (end) *end = 0;
            u32 value = 0;
            if (!ParseHexColor(equals, &value)) continue;
            if (std::strcmp(line, "color_background") == 0) palette.background = value;
            else if (std::strcmp(line, "color_panel") == 0) palette.panel = value;
            else if (std::strcmp(line, "color_text") == 0) palette.ink = value;
            else if (std::strcmp(line, "color_muted") == 0) palette.muted = value;
            else if (std::strcmp(line, "color_accent") == 0) palette.accent = value;
            else if (std::strcmp(line, "color_accent_dark") == 0) palette.accentDark = value;
            else if (std::strcmp(line, "color_line") == 0) palette.line = value;
        }
        std::fclose(file);
    }
}

namespace UI
{
    const Palette& Colors()
    {
        switch (Settings::ThemeForModule(Settings::Current().activeModule))
        {
            case Settings::Theme::Midnight:
                palette = { C2D_Color32(24, 29, 43, 255), C2D_Color32(39, 47, 66, 255),
                    C2D_Color32(238, 242, 248, 255), C2D_Color32(164, 177, 198, 255),
                    C2D_Color32(83, 151, 214, 255), C2D_Color32(57, 116, 180, 255),
                    C2D_Color32(65, 77, 101, 255) };
                break;
            case Settings::Theme::Mint:
                palette = { C2D_Color32(229, 243, 238, 255), C2D_Color32(250, 255, 253, 255), C2D_Color32(28, 54, 54, 255), C2D_Color32(91, 121, 116, 255), C2D_Color32(52, 164, 143, 255), C2D_Color32(30, 119, 104, 255), C2D_Color32(199, 224, 216, 255) };
                break;
            case Settings::Theme::Ocean:
                palette = { C2D_Color32(222,239,247,255), C2D_Color32(247,253,255,255), C2D_Color32(25,51,68,255), C2D_Color32(91,119,135,255), C2D_Color32(43,139,184,255), C2D_Color32(28,101,145,255), C2D_Color32(190,218,231,255) };
                break;
            case Settings::Theme::Sunset:
                palette = { C2D_Color32(250,231,220,255), C2D_Color32(255,249,243,255), C2D_Color32(72,43,51,255), C2D_Color32(145,105,103,255), C2D_Color32(222,111,92,255), C2D_Color32(170,72,70,255), C2D_Color32(234,204,188,255) };
                break;
            case Settings::Theme::Mono:
                palette = { C2D_Color32(226,228,231,255), C2D_Color32(250,250,250,255), C2D_Color32(35,38,42,255), C2D_Color32(108,113,120,255), C2D_Color32(83,91,101,255), C2D_Color32(53,59,67,255), C2D_Color32(203,207,212,255) };
                break;
            case Settings::Theme::Lavender:
                palette = { C2D_Color32(239,231,249,255), C2D_Color32(255,251,255,255), C2D_Color32(55,42,74,255), C2D_Color32(126,111,145,255), C2D_Color32(157,119,204,255), C2D_Color32(112,79,158,255), C2D_Color32(220,207,236,255) };
                break;
            case Settings::Theme::Forest:
                palette = { C2D_Color32(230,239,222,255), C2D_Color32(250,255,246,255), C2D_Color32(43,58,39,255), C2D_Color32(105,124,96,255), C2D_Color32(105,151,82,255), C2D_Color32(67,112,55,255), C2D_Color32(204,220,192,255) };
                break;
            default:
                palette = { C2D_Color32(241, 237, 228, 255), C2D_Color32(255, 255, 255, 255),
                    C2D_Color32(37, 43, 53, 255), C2D_Color32(116, 125, 137, 255),
                    C2D_Color32(120, 101, 201, 255), C2D_Color32(89, 71, 167, 255),
                    C2D_Color32(226, 222, 214, 255) };
                break;
        }
        if (!importedPrefsLoaded)
        {
            ImportedThemePrefs::Load();
            importedPrefsLoaded = true;
        }
        const char* importedFolder =
            ImportedThemePrefs::ForModule(Settings::Current().activeModule);
        const u8 baseTheme = static_cast<u8>(
            Settings::ThemeForModule(Settings::Current().activeModule));
        if (importedFolder && *importedFolder)
        {
            if (!cachedImportedPaletteReady ||
                std::strncmp(importedFolder, cachedPaletteFolder,
                    sizeof(cachedPaletteFolder)) != 0 ||
                cachedBaseTheme != baseTheme)
            {
                std::snprintf(cachedPaletteFolder, sizeof(cachedPaletteFolder),
                    "%.47s", importedFolder);
                cachedBaseTheme = baseTheme;
                ApplyImportedPalette(importedFolder);
                cachedImportedPalette = palette;
                cachedImportedPaletteReady = true;
            }
            else
                palette = cachedImportedPalette;
        }
        else
        {
            cachedPaletteFolder[0] = 0;
            cachedImportedPaletteReady = false;
        }
        return palette;
    }

    void DrawImportedThemePreview(const char* folder, float x, float y,
        float width, float height)
    {
        const char* requested = folder ? folder : "";
        if (std::strncmp(requested, previewFolder, sizeof(previewFolder)) != 0)
        {
            if (previewReady) C3D_TexDelete(&previewTexture);
            previewTexture = {};
            previewReady = false;
            std::snprintf(previewFolder, sizeof(previewFolder), "%.47s", requested);
            if (*previewFolder)
            {
                char path[224] = {};
                std::snprintf(path, sizeof(path),
                    "sdmc:/3ds/3DSML/themes/%.47s/preview.rgb565", previewFolder);
                struct stat previewInfo = {};
                if (stat(path, &previewInfo) != 0)
                    std::snprintf(path, sizeof(path),
                        "sdmc:/3ds/3DSML/themes/%.47s/background_top.rgb565", previewFolder);
                previewReady = LoadRgb565Texture(path, true, &previewTexture, &previewSub);
            }
        }
        FillRect(x, y, width, height, Colors().panel);
        if (previewReady)
        {
            const C2D_Image image = { &previewTexture, &previewSub };
            C2D_DrawImageAt(image, x + stereoOffset, y, 0.0f, nullptr, width / 400.0f, height / 240.0f);
        }
        else
            DrawCenteredText("No converted artwork", x + width / 2.0f,
                y + height / 2.0f - 4.0f, 0.31f, Colors().muted);
        DrawLine(x, y, x + width, y, 1.0f, Colors().line);
        DrawLine(x, y + height, x + width, y + height, 1.0f, Colors().line);
        DrawLine(x, y, x, y + height, 1.0f, Colors().line);
        DrawLine(x + width, y, x + width, y + height, 1.0f, Colors().line);
    }

    void DrawMusicArtwork(const char* rgb565Path, float x, float y,
        float width, float height)
    {
        const char* requested = rgb565Path ? rgb565Path : "";
        if (std::strncmp(requested, musicArtworkPath, sizeof(musicArtworkPath)) != 0)
        {
            if (musicArtworkReady) C3D_TexDelete(&musicArtworkTexture);
            musicArtworkTexture = {};
            musicArtworkReady = false;
            std::snprintf(musicArtworkPath, sizeof(musicArtworkPath), "%.223s", requested);
            if (*musicArtworkPath)
                musicArtworkReady = LoadRgb565Texture(musicArtworkPath, false,
                    &musicArtworkTexture, &musicArtworkSub);
            if (musicArtworkReady)
                C3D_TexSetFilter(&musicArtworkTexture, GPU_LINEAR, GPU_LINEAR);
        }
        FillRect(x, y, width, height, Colors().panel);
        if (musicArtworkReady)
        {
            const C2D_Image image = { &musicArtworkTexture, &musicArtworkSub };
            C2D_DrawImageAt(image, x + stereoOffset, y, 0.0f, nullptr,
                width / 240.0f, height / 240.0f);
        }
        else
            DrawCenteredText("No embedded cover art", x + width / 2.0f,
                y + height / 2.0f - 4.0f, 0.30f, Colors().muted);
    }

    void PrepareThemeBackground()
    {
        EnsureImportedTextures();
    }

    void DrawThemeBackground(bool topScreen)
    {
        EnsureImportedTextures();
        if (topScreen && importedTopReady)
        {
            const C2D_Image image = { &importedTopTexture, &importedTopSub };
            C2D_DrawImageAt(image, stereoOffset, 0.0f, 0.0f);
        }
        else if (!topScreen && importedBottomReady)
        {
            const C2D_Image image = { &importedBottomTexture, &importedBottomSub };
            C2D_DrawImageAt(image, 0.0f, 0.0f, 0.0f);
        }
    }

    bool Initialize()
    {
        if (!C3D_Init(C3D_DEFAULT_CMDBUF_SIZE))
            return false;

        if (!C2D_Init(C2D_DEFAULT_MAX_OBJECTS))
        {
            C3D_Fini();
            return false;
        }

        C2D_Prepare();
        ptmuReady = R_SUCCEEDED(ptmuInit());
        mcuHwcReady = R_SUCCEEDED(mcuHwcInit());
        topTarget = C2D_CreateScreenTarget(GFX_TOP, GFX_LEFT);
        topRightTarget = C2D_CreateScreenTarget(GFX_TOP, GFX_RIGHT);
        bottomTarget = C2D_CreateScreenTarget(GFX_BOTTOM, GFX_LEFT);
        textBuffer = C2D_TextBufNew(8192);

        if (!topTarget || !topRightTarget || !bottomTarget || !textBuffer)
        {
            if (textBuffer)
                C2D_TextBufDelete(textBuffer);
            textBuffer = nullptr;
            topTarget = nullptr;
            topRightTarget = nullptr;
            bottomTarget = nullptr;
            if (ptmuReady)
            {
                ptmuExit();
                ptmuReady = false;
            }
            if (mcuHwcReady)
            {
                mcuHwcExit();
                mcuHwcReady = false;
            }
            C2D_Fini();
            C3D_Fini();
            return false;
        }
        return true;
    }

    void Shutdown()
    {
        ReleaseImportedTextures();
        if (musicArtworkReady) C3D_TexDelete(&musicArtworkTexture);
        musicArtworkTexture = {};
        musicArtworkReady = false;
        musicArtworkPath[0] = 0;
        if (previewReady) C3D_TexDelete(&previewTexture);
        previewTexture = {};
        previewReady = false;
        previewFolder[0] = 0;
        loadedThemeFolder[0] = 0;
        cachedPaletteFolder[0] = 0;
        cachedImportedPaletteReady = false;
        if (textBuffer)
        {
            C2D_TextBufDelete(textBuffer);
            textBuffer = nullptr;
        }

        if (ptmuReady)
        {
            ptmuExit();
            ptmuReady = false;
        }
        if (mcuHwcReady)
        {
            mcuHwcExit();
            mcuHwcReady = false;
        }
        batteryPercent = -1;
        batteryCharging = false;

        C2D_Fini();
        C3D_Fini();
        topTarget = nullptr;
        topRightTarget = nullptr;
        bottomTarget = nullptr;
    }

    void BeginFrame()
    {
        ++uiFrame;
        if (textBuffer)
            C2D_TextBufClear(textBuffer);
        C3D_FrameBegin(C3D_FRAME_SYNCDRAW);
    }

    void EndFrame()
    {
        C3D_FrameEnd(0);
    }

    C3D_RenderTarget* TopTarget()
    {
        return topTarget;
    }

    C3D_RenderTarget* TopRightTarget()
    {
        return topRightTarget;
    }

    C3D_RenderTarget* BottomTarget()
    {
        return bottomTarget;
    }

    void SetStereoOffset(float pixels)
    {
        stereoEyeOffset = pixels;
        stereoDepthMultiplier = 1.0f;
        stereoOffset = pixels;
    }

    void SetStereoDepth(float multiplier)
    {
        if (multiplier < 0.0f) multiplier = 0.0f;
        if (multiplier > 3.0f) multiplier = 3.0f;
        stereoDepthMultiplier = multiplier;
        stereoOffset = stereoEyeOffset * stereoDepthMultiplier;
    }

    void FillRect(float x, float y, float width, float height, u32 color)
    {
        // Keep full-screen fills and thin separators square; round other
        // shared UI surfaces without changing their layout or hit boxes.
        if (width < 8.0f || height < 8.0f || (width >= 319.0f && height >= 239.0f))
        {
            C2D_DrawRectSolid(x + stereoOffset, y, 0.5f, width, height, color);
            return;
        }
        const float radius = height < 10.0f ? height * 0.25f :
            (width < 10.0f ? width * 0.25f : 4.0f);
        C2D_DrawRectSolid(x + radius + stereoOffset, y, 0.5f,
            width - radius * 2.0f, height, color);
        C2D_DrawRectSolid(x + stereoOffset, y + radius, 0.5f,
            width, height - radius * 2.0f, color);
        C2D_DrawCircleSolid(x + radius + stereoOffset, y + radius,
            0.5f, radius, color);
        C2D_DrawCircleSolid(x + width - radius + stereoOffset, y + radius,
            0.5f, radius, color);
        C2D_DrawCircleSolid(x + radius + stereoOffset, y + height - radius,
            0.5f, radius, color);
        C2D_DrawCircleSolid(x + width - radius + stereoOffset, y + height - radius,
            0.5f, radius, color);
    }

    void DrawLine(float x0, float y0, float x1, float y1, float thickness, u32 color)
    {
        C2D_DrawLine(x0 + stereoOffset, y0, color, x1 + stereoOffset, y1, color, thickness, 0.5f);
    }

    void DrawText(const char* value, float x, float y, float scale, u32 color)
    {
        if (!value || !textBuffer)
            return;

        C2D_Text text = {};
        C2D_TextParse(&text, textBuffer, value);
        C2D_TextOptimize(&text);
        C2D_DrawText(&text, C2D_WithColor, x + stereoOffset, y, 0.5f, scale, scale, color);
    }

    void DrawCenteredText(const char* value, float centerX, float y, float scale, u32 color)
    {
        if (!value || !textBuffer)
            return;

        C2D_Text text = {};
        C2D_TextParse(&text, textBuffer, value);
        C2D_TextOptimize(&text);
        C2D_DrawText(&text, C2D_WithColor, centerX + stereoOffset - text.width * scale / 2.0f,
            y, 0.5f, scale, scale, color);
    }

    void DrawTransition(u8 alpha, float width)
    {
        FillRect(0, 0, width, 240, C2D_Color32(14, 17, 24, alpha));
    }

    void DrawStatusBar()
    {
        const Palette& colors = Colors();
        const u32 bar = C2D_Color32(34, 37, 45, 255);
        const u32 icon = C2D_Color32(235, 238, 244, 255);
        FillRect(0, 0, 400, 24, bar);
        FillRect(0, 23, 400, 1, colors.accentDark);
        DrawText("3DSML", 10, 5, 0.48f, icon);
        const std::time_t now = std::time(nullptr);
        std::tm* localTime = std::localtime(&now);
        char clockText[8] = "--:--";
        if (localTime)
            std::strftime(clockText, sizeof(clockText), "%H:%M", localTime);
        DrawCenteredText(clockText, 200, 5, 0.42f, icon);

        // Small HOME-menu-like Wi-Fi meter. A zero strength means disconnected.
        const u8 wifi = osGetWifiStrength();
        for (int index = 0; index < 3; ++index)
        {
            const float height = 4.0f + index * 3.0f;
            FillRect(327.0f + index * 5.0f, 19.0f - height, 3.0f, height,
                index < wifi ? icon : C2D_Color32(93, 98, 108, 255));
        }

        // PTMU_GetBatteryLevel only reports five coarse bars. MCUHWC provides
        // the actual integer percentage shown by Rosalina (0-100).
        if ((uiFrame % 60) == 1)
        {
            u8 measuredLevel = 0;
            batteryPercent = (mcuHwcReady &&
                R_SUCCEEDED(MCUHWC_GetBatteryLevel(&measuredLevel)) &&
                measuredLevel <= 100) ? static_cast<int>(measuredLevel) : -1;
            u8 charging = 0;
            batteryCharging = ptmuReady &&
                R_SUCCEEDED(PTMU_GetBatteryChargeState(&charging)) && charging != 0;
        }

        FillRect(346, 6, 38, 14, C2D_Color32(93, 98, 108, 255));
        FillRect(384, 10, 3, 6, icon);
        if (batteryPercent >= 0)
        {
            const float fillWidth = 32.0f * static_cast<float>(batteryPercent) / 100.0f;
            if (fillWidth > 0.0f)
                FillRect(348, 8, fillWidth, 10, bar);
        }
        if (batteryCharging)
        {
            DrawLine(378.0f, 8.0f, 374.0f, 13.0f, 1.5f, icon);
            DrawLine(374.0f, 13.0f, 377.0f, 13.0f, 1.5f, icon);
            DrawLine(377.0f, 13.0f, 374.0f, 18.0f, 1.5f, icon);
        }
        char batteryText[16] = {};
        if (batteryPercent >= 0)
            std::snprintf(batteryText, sizeof(batteryText), "%d%%", batteryPercent);
        else
            std::snprintf(batteryText, sizeof(batteryText), "--%%");
        DrawCenteredText(batteryText, 365, 7, 0.40f, C2D_Color32(255, 255, 255, 255));
    }

    void DrawLoadingScreen(const char* title, const char* message)
    {
        const Palette& colors = Colors();
        for (int frame = 0; frame < 8; ++frame)
        {
            BeginFrame();
            C2D_TargetClear(TopTarget(), colors.background);
            C2D_SceneBegin(TopTarget());
            SetStereoOffset(-1.5f);
            DrawStatusBar();
            DrawCenteredText(title ? title : "Loading", 200, 76, 0.82f, colors.ink);
            DrawCenteredText(message ? message : "Please wait", 200, 116, 0.42f, colors.muted);

            C2D_TargetClear(TopRightTarget(), colors.background);
            C2D_SceneBegin(TopRightTarget());
            SetStereoOffset(1.5f);
            DrawStatusBar();
            DrawCenteredText(title ? title : "Loading", 200, 76, 0.82f, colors.ink);
            DrawCenteredText(message ? message : "Please wait", 200, 116, 0.42f, colors.muted);

            C2D_TargetClear(BottomTarget(), colors.background);
            C2D_SceneBegin(BottomTarget());
            SetStereoOffset(0.0f);
            const float centerX = 160.0f;
            const float centerY = 105.0f;
            for (int dot = 0; dot < 8; ++dot)
            {
                const int active = (frame + dot) % 8;
                const float x = centerX + (dot - 3.5f) * 15.0f;
                const u32 shade = active < 3 ? colors.accent : colors.line;
                FillRect(x, centerY, 8, 8, shade);
            }
            DrawCenteredText("3DSML", 160, 132, 0.42f, colors.muted);
            EndFrame();
            SetStereoOffset(0.0f);
            gspWaitForVBlank();
        }
    }

    void ShowPopup(const char* title, const char* message)
    {
        std::snprintf(popupTitle, sizeof(popupTitle), "%s", title ? title : "Notice");
        std::snprintf(popupMessage, sizeof(popupMessage), "%s", message ? message : "");
        popupScrollLine = 0;
        popupVisible = true;
    }

    void ScrollPopup(int lines)
    {
        if (lines < 0)
        {
            const unsigned amount = static_cast<unsigned>(-lines);
            popupScrollLine = popupScrollLine > amount ? popupScrollLine - amount : 0;
        }
        else
            popupScrollLine += static_cast<unsigned>(lines);
    }

    void DismissPopup() { popupVisible = false; }
    bool PopupVisible() { return popupVisible; }

    void DrawPopup()
    {
        if (!popupVisible) return;
        const Palette& colors = Colors();
        FillRect(18, 12, 284, 208, colors.line);
        FillRect(20, 14, 280, 204, colors.panel);
        FillRect(20, 14, 280, 25, colors.accentDark);
        DrawText(popupTitle, 30, 19, 0.48f, colors.panel);

        constexpr unsigned maxLineLength = 30;
        constexpr unsigned visibleLines = 9;
        constexpr unsigned maxWrappedLines = 128;
        char wrapped[maxWrappedLines][40] = {};
        unsigned totalLines = 0;
        unsigned lineLength = 0;
        char line[40] = {};

        // Wrap at word boundaries. Only split a word when it is itself longer
        // than the available line, as with long URLs or diagnostic tokens.
        const char* cursor = popupMessage;
        while (*cursor && totalLines < maxWrappedLines)
        {
            if (*cursor == '\n')
            {
                if (lineLength)
                {
                    line[lineLength] = '\0';
                    std::snprintf(wrapped[totalLines++], sizeof(wrapped[0]), "%s", line);
                    lineLength = 0;
                }
                else
                    wrapped[totalLines++][0] = '\0';
                ++cursor;
                continue;
            }
            if (*cursor == ' ' || *cursor == '\t' || *cursor == '\r')
            {
                while (*cursor == ' ' || *cursor == '\t' || *cursor == '\r')
                    ++cursor;
                if (!lineLength)
                    continue;

                const char* wordEnd = cursor;
                while (*wordEnd && *wordEnd != ' ' && *wordEnd != '\t' &&
                    *wordEnd != '\r' && *wordEnd != '\n')
                    ++wordEnd;
                const unsigned wordLength = static_cast<unsigned>(wordEnd - cursor);
                if (lineLength + 1 + wordLength > maxLineLength)
                {
                    line[lineLength] = '\0';
                    std::snprintf(wrapped[totalLines++], sizeof(wrapped[0]), "%s", line);
                    lineLength = 0;
                }
                else
                    line[lineLength++] = ' ';
                continue;
            }

            line[lineLength++] = *cursor++;
            if (lineLength >= maxLineLength)
            {
                line[lineLength] = '\0';
                std::snprintf(wrapped[totalLines++], sizeof(wrapped[0]), "%s", line);
                lineLength = 0;
            }
        }
        if (lineLength && totalLines < maxWrappedLines)
        {
            line[lineLength] = '\0';
            std::snprintf(wrapped[totalLines++], sizeof(wrapped[0]), "%s", line);
        }

        const unsigned maxScroll = totalLines > visibleLines ?
            totalLines - visibleLines : 0;
        if (popupScrollLine > maxScroll) popupScrollLine = maxScroll;

        float y = 45.0f;
        unsigned drawnLines = 0;
        for (unsigned i = popupScrollLine; i < totalLines &&
            drawnLines < visibleLines; ++i)
        {
            if (wrapped[i][0])
                DrawText(wrapped[i], 30, y, 0.42f, colors.ink);
            y += 17.0f;
            ++drawnLines;
        }

        if (popupScrollLine > 0)
            DrawText("^ More above", 30, 202, 0.34f, colors.muted);
        if (popupScrollLine < maxScroll)
            DrawText("v More below", 210, 202, 0.34f, colors.muted);
        DrawText("UP/DOWN Scroll   A/B Close", 30, 211, 0.33f, colors.accentDark);
    }

    void DrawSelection(float x, float y, float width, float height)
    {
        // Selection is drawn at its actual row position. A single shared
        // animated rectangle caused multiple controls to pull it around.
        // Keep the highlight clean and aligned with the selected item.
        FillRect(x, y, width, height, palette.accent);
    }

    void DrawButton(const char* label, float x, float y, float width, bool selected)
    {
        FillRect(x, y, width, 25, palette.panel);
        if (selected)
        {
            DrawSelection(x, y, width, 25);
            DrawCenteredText(label, x + width / 2.0f, y + 6,
                0.42f, palette.panel);
        }
        else
            DrawCenteredText(label, x + width / 2.0f, y + 6, 0.42f, palette.ink);
    }
}
