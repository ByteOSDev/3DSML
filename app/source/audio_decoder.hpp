#pragma once

namespace AudioDecoder
{
    bool Play(const char* path);
    void Update();
    void Stop();
    void Shutdown();
    const char* Message();
}
