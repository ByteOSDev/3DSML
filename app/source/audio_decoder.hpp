#pragma once

namespace AudioDecoder
{
    bool Play(const char* path);
    void Update();
    void SetPaused(bool paused);
    void Stop();
    void Shutdown();
    const char* Message();
    bool IsFinished();
    bool SetVolume(float volume);
    bool SeekRelative(bool forward);
}
