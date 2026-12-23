#pragma once
#include <3ds.h>
#include <citro3d.h>

namespace ModelViewer
{
    bool Initialize();
    void Shutdown();
    void Render(C3D_RenderTarget* target, float eyeOffset);
    void DrawInfo();
    void DrawControls();
    bool Update(u32 pressed, bool touchPressed, const touchPosition& touch);
}
