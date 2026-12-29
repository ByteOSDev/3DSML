#pragma once

#include <3ds.h>
#include <citro2d.h>

namespace UI
{
    struct Palette
    {
        u32 background;
        u32 panel;
        u32 ink;
        u32 muted;
        u32 accent;
        u32 accentDark;
        u32 line;
    };

    const Palette& Colors();

    bool Initialize();
    void Shutdown();
    void BeginFrame();
    void EndFrame();
    C3D_RenderTarget* TopTarget();
    C3D_RenderTarget* TopRightTarget();
    C3D_RenderTarget* BottomTarget();

    void SetStereoOffset(float pixels);
    void SetStereoDepth(float multiplier);
    void FillRect(float x, float y, float width, float height, u32 color);
    void DrawLine(float x0, float y0, float x1, float y1, float thickness, u32 color);
    void DrawText(const char* value, float x, float y, float scale, u32 color);
    void DrawCenteredText(const char* value, float centerX, float y, float scale, u32 color);
    void DrawStatusBar();
    void PrepareThemeBackground();
    void DrawThemeBackground(bool topScreen);
    void DrawImportedThemePreview(const char* folder, float x, float y, float width, float height);
    void DrawMusicArtwork(const char* rgb565Path, float x, float y, float width, float height);
    void DrawLoadingScreen(const char* title, const char* message);
    void DrawTransition(u8 alpha, float width);
    void DrawButton(const char* label, float x, float y, float width, bool selected);
    void DrawSelection(float x, float y, float width, float height);
    void ShowPopup(const char* title, const char* message);
    void DrawPopup();
    void ScrollPopup(int lines);
    void DismissPopup();
    bool PopupVisible();
}
