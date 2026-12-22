#pragma once

#include <3ds.h>
#include <citro2d.h>

namespace UI
{
    constexpr u32 COLOR_BACKGROUND = C2D_Color32(241, 237, 228, 255);
    constexpr u32 COLOR_PANEL      = C2D_Color32(255, 255, 255, 255);
    constexpr u32 COLOR_INK        = C2D_Color32(37, 43, 53, 255);
    constexpr u32 COLOR_MUTED      = C2D_Color32(116, 125, 137, 255);
    constexpr u32 COLOR_ACCENT     = C2D_Color32(120, 101, 201, 255);
    constexpr u32 COLOR_ACCENT_DK  = C2D_Color32(89, 71, 167, 255);
    constexpr u32 COLOR_LINE       = C2D_Color32(226, 222, 214, 255);

    bool Initialize();
    void Shutdown();
    void BeginFrame();
    void EndFrame();
    C3D_RenderTarget* TopTarget();
    C3D_RenderTarget* BottomTarget();

    void FillRect(float x, float y, float width, float height, u32 color);
    void DrawText(const char* value, float x, float y, float scale, u32 color);
    void DrawCenteredText(const char* value, float centerX, float y, float scale, u32 color);
    void DrawStatusBar();
}
