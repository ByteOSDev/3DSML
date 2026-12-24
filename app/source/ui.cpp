#include "ui.hpp"
#include "settings.hpp"
#include "imported_theme_prefs.hpp"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>

namespace
{
    C2D_TextBuf textBuffer = nullptr;
    C3D_RenderTarget* topTarget = nullptr;
    C3D_RenderTarget* topRightTarget = nullptr;
    C3D_RenderTarget* bottomTarget = nullptr;
    bool ptmuReady = false;
    bool popupVisible = false;
    unsigned long long uiFrame = 0;
    char popupTitle[48] = {};
    char popupMessage[128] = {};
    UI::Palette palette = {
        C2D_Color32(241, 237, 228, 255), C2D_Color32(255, 255, 255, 255),
        C2D_Color32(37, 43, 53, 255), C2D_Color32(116, 125, 137, 255),
        C2D_Color32(120, 101, 201, 255), C2D_Color32(89, 71, 167, 255),
        C2D_Color32(226, 222, 214, 255)
    };
    bool importedPrefsLoaded = false;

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
        unsigned long red = 0, green = 0, blue = 0, count = 0;
        for (unsigned i = 0; i < 2048; ++i)
        {
            u16 pixel = 0;
            if (std::fread(&pixel, sizeof(pixel), 1, file) != 1) break;
            red += (pixel >> 11) & 31;
            green += (pixel >> 5) & 63;
            blue += pixel & 31;
            ++count;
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
        ApplyImportedPalette(ImportedThemePrefs::ForModule(Settings::Current().activeModule));
        return palette;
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
            C2D_Fini();
            C3D_Fini();
            return false;
        }
        return true;
    }

    void Shutdown()
    {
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

    void FillRect(float x, float y, float width, float height, u32 color)
    {
        C2D_DrawRectSolid(x, y, 0.5f, width, height, color);
    }

    void DrawLine(float x0, float y0, float x1, float y1, float thickness, u32 color)
    {
        C2D_DrawLine(x0, y0, color, x1, y1, color, thickness, 0.5f);
    }

    void DrawText(const char* value, float x, float y, float scale, u32 color)
    {
        if (!value || !textBuffer)
            return;

        C2D_Text text = {};
        C2D_TextParse(&text, textBuffer, value);
        C2D_TextOptimize(&text);
        C2D_DrawText(&text, C2D_WithColor, x, y, 0.5f, scale, scale, color);
    }

    void DrawCenteredText(const char* value, float centerX, float y, float scale, u32 color)
    {
        if (!value || !textBuffer)
            return;

        C2D_Text text = {};
        C2D_TextParse(&text, textBuffer, value);
        C2D_TextOptimize(&text);
        C2D_DrawText(&text, C2D_WithColor, centerX - text.width * scale / 2.0f,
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

        // PTMU reports battery levels as five coarse bars on 3DS hardware.
        u8 battery = 0;
        u8 charging = 0;
        if (ptmuReady)
        {
            PTMU_GetBatteryLevel(&battery);
            PTMU_GetBatteryChargeState(&charging);
        }
        FillRect(346, 6, 38, 14, C2D_Color32(93, 98, 108, 255));
        FillRect(384, 10, 3, 6, icon);
        FillRect(348, 8, 34, 10, bar);
        char batteryText[8] = {};
        std::snprintf(batteryText, sizeof(batteryText), "%u%%",
            static_cast<unsigned>(battery > 5 ? 100 : battery * 20));
        // Keep the percentage high-contrast and large enough to read at a glance.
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
            DrawStatusBar();
            DrawCenteredText(title ? title : "Loading", 200, 76, 0.82f, colors.ink);
            DrawCenteredText(message ? message : "Please wait", 200, 116, 0.42f, colors.muted);

            C2D_TargetClear(BottomTarget(), colors.background);
            C2D_SceneBegin(BottomTarget());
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
            gspWaitForVBlank();
        }
    }

    void ShowPopup(const char* title, const char* message)
    {
        std::snprintf(popupTitle, sizeof(popupTitle), "%s", title ? title : "Notice");
        std::snprintf(popupMessage, sizeof(popupMessage), "%s", message ? message : "");
        popupVisible = true;
    }

    void DismissPopup() { popupVisible = false; }
    bool PopupVisible() { return popupVisible; }

    void DrawPopup()
    {
        if (!popupVisible) return;
        const Palette& colors = Colors();
        FillRect(24, 66, 272, 108, colors.line);
        FillRect(26, 68, 268, 104, colors.panel);
        FillRect(26, 68, 268, 22, colors.accentDark);
        DrawText(popupTitle, 36, 73, 0.43f, colors.panel);
        DrawText(popupMessage, 36, 101, 0.34f, colors.ink);
        DrawText("A / B  Close", 36, 151, 0.36f, colors.accentDark);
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
