#include "ui.hpp"
#include "settings.hpp"
#include <cstdio>
#include <cmath>
#include <ctime>

namespace
{
    C2D_TextBuf textBuffer = nullptr;
    C3D_RenderTarget* topTarget = nullptr;
    C3D_RenderTarget* bottomTarget = nullptr;
    bool ptmuReady = false;
    bool popupVisible = false;
    unsigned long long uiFrame = 0;
    char popupTitle[48] = {};
    char popupMessage[128] = {};
    float buttonX = 0.0f, buttonY = 0.0f, buttonW = 0.0f;
    bool buttonReady = false;
    UI::Palette palette = {
        C2D_Color32(241, 237, 228, 255), C2D_Color32(255, 255, 255, 255),
        C2D_Color32(37, 43, 53, 255), C2D_Color32(116, 125, 137, 255),
        C2D_Color32(120, 101, 201, 255), C2D_Color32(89, 71, 167, 255),
        C2D_Color32(226, 222, 214, 255)
    };
}

namespace UI
{
    const Palette& Colors()
    {
        switch (Settings::Current().theme)
        {
            case Settings::Theme::Midnight:
                palette = { C2D_Color32(24, 29, 43, 255), C2D_Color32(39, 47, 66, 255),
                    C2D_Color32(238, 242, 248, 255), C2D_Color32(164, 177, 198, 255),
                    C2D_Color32(83, 151, 214, 255), C2D_Color32(57, 116, 180, 255),
                    C2D_Color32(65, 77, 101, 255) };
                break;
            case Settings::Theme::Mint:
                palette = { C2D_Color32(229, 243, 238, 255), C2D_Color32(250, 255, 253, 255),
                    C2D_Color32(28, 54, 54, 255), C2D_Color32(91, 121, 116, 255),
                    C2D_Color32(52, 164, 143, 255), C2D_Color32(30, 119, 104, 255),
                    C2D_Color32(199, 224, 216, 255) };
                break;
            default:
                palette = { C2D_Color32(241, 237, 228, 255), C2D_Color32(255, 255, 255, 255),
                    C2D_Color32(37, 43, 53, 255), C2D_Color32(116, 125, 137, 255),
                    C2D_Color32(120, 101, 201, 255), C2D_Color32(89, 71, 167, 255),
                    C2D_Color32(226, 222, 214, 255) };
                break;
        }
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
        bottomTarget = C2D_CreateScreenTarget(GFX_BOTTOM, GFX_LEFT);
        textBuffer = C2D_TextBufNew(8192);

        if (!topTarget || !bottomTarget || !textBuffer)
        {
            if (textBuffer)
                C2D_TextBufDelete(textBuffer);
            textBuffer = nullptr;
            topTarget = nullptr;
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
        if (!buttonReady)
        {
            buttonX = x; buttonY = y; buttonW = width; buttonReady = true;
        }
        if (Settings::Current().animations)
        {
            buttonX += (x - buttonX) * 0.30f;
            buttonY += (y - buttonY) * 0.30f;
            buttonW += (width - buttonW) * 0.30f;
        }
        else
        {
            buttonX = x; buttonY = y; buttonW = width;
        }
        FillRect(buttonX, buttonY, buttonW, height, palette.accent);
        const float wave = 0.5f + 0.5f *
            std::sin(static_cast<float>(uiFrame) * 0.09f);
        const u8 alpha = static_cast<u8>(90.0f + wave * 120.0f);
        FillRect(buttonX + 2, buttonY + height - 3, buttonW - 4, 2,
            C2D_Color32(255, 255, 255, alpha));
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
