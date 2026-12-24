#pragma once

namespace BCSTMStream
{
    bool Play(const char* path, char* message, unsigned messageSize);
    void Update();
    void Stop();
    bool IsPlaying();
}
