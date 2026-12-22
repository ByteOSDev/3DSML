#include "ui.hpp"

namespace
{
    C2D_TextBuf textBuffer = nullptr;
    C3D_RenderTarget* topTarget = nullptr;
    C3D_RenderTarget* bottomTarget = nullptr;
}

namespace UI
{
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
        topTarget = C2D_CreateScreenTarget(GFX_TOP, GFX_LEFT);
        bottomTarget = C2D_CreateScreenTarget(GFX_BOTTOM, GFX_LEFT);
        textBuffer = C2D_TextBufNew(4096);

        return topTarget && bottomTarget && textBuffer;
    }

    void Shutdown()
    {
        if (textBuffer)
        {
            C2D_TextBufDelete(textBuffer);
            textBuffer = nullptr;
        }

        C2D_Fini();
        C3D_Fini();
        topTarget = nullptr;
        bottomTarget = nullptr;
    }

    void BeginFrame()
    {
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

    void DrawText(const char* value, float x, float y, float scale, u32 color)
    {
        if (!value || !textBuffer)
            return;

        C2D_TextBufClear(textBuffer);
        C2D_Text text = {};
        C2D_TextParse(&text, textBuffer, value);
        C2D_TextOptimize(&text);
        C2D_DrawText(&text, C2D_WithColor, x, y, 0.5f, scale, scale, color);
    }

    void DrawCenteredText(const char* value, float centerX, float y, float scale, u32 color)
    {
        if (!value || !textBuffer)
            return;

        C2D_TextBufClear(textBuffer);
        C2D_Text text = {};
        C2D_TextParse(&text, textBuffer, value);
        C2D_TextOptimize(&text);
        C2D_DrawText(&text, C2D_WithColor, centerX - text.width * scale / 2.0f,
            y, 0.5f, scale, scale, color);
    }

    void DrawStatusBar()
    {
        FillRect(0, 0, 400, 22, COLOR_INK);
        DrawText("3DSML", 12, 5, 0.48f, COLOR_PANEL);
        DrawText("O3DS DEVELOPMENT BUILD", 260, 5, 0.38f, COLOR_PANEL);
    }
}
