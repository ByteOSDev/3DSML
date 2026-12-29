#include "audio_decoder.hpp"
#include "audio_backend.hpp"
#include "bcstm_stream.hpp"
#include "m4a_adapter.hpp"

#include <3ds.h>
#include <opendsp/audio.h>
#include <cstdio>
#include <cstring>

namespace
{
    opendspAudioStream* compressedStream = nullptr;
    bool compressedEngineReady = false;
    bool closePending = false;
    bool playbackFinished = false;
    char message[96] = "No audio selected";
    const char* convertedM4aPath = "sdmc:/3ds/3DSML/music/.current-m4a-playback.aac";

    void SetMessage(const char* value)
    {
        std::snprintf(message, sizeof(message), "%s", value ? value : "Audio error");
    }

    bool CloseCompressedStream()
    {
        if (!compressedStream)
            return true;

        opendspAudioStop(compressedStream);
        const Result result = opendspAudioClose(&compressedStream);
        if (R_FAILED(result))
        {
            closePending = true;
            return false;
        }

        closePending = false;
        std::remove(convertedM4aPath);
        if (compressedEngineReady)
        {
            opendspAudioExit();
            compressedEngineReady = false;
        }
        return true;
    }

    bool IsExtension(const char* extension, const char* lower, const char* upper)
    {
        return std::strcmp(extension, lower) == 0 ||
            std::strcmp(extension, upper) == 0;
    }
}

namespace AudioDecoder
{
    bool Play(const char* path)
    {
        Stop();
        playbackFinished = false;
        if (!path || !*path)
        {
            SetMessage("Invalid audio path");
            return false;
        }
        if (compressedStream || closePending)
        {
            SetMessage("Previous audio stream is still closing");
            return false;
        }

        const char* dot = std::strrchr(path, '.');
        char conversionError[96] = {};
        const bool m4a = dot && IsExtension(dot, ".m4a", ".M4A");
        const char* playbackPath = path;
        if (m4a)
        {
            std::remove(convertedM4aPath);
            if (!M4AAdapter::ConvertToAdts(path, convertedM4aPath,
                conversionError, sizeof(conversionError)))
            {
                SetMessage(conversionError[0] ? conversionError : "M4A conversion failed");
                return false;
            }
            playbackPath = convertedM4aPath;
            dot = std::strrchr(playbackPath, '.');
        }
        if (!dot)
        {
            SetMessage("Unknown audio format");
            return false;
        }

        if (IsExtension(dot, ".bcstm", ".BCSTM"))
            return BCSTMStream::Play(path, message, sizeof(message));

        const bool mp3 = IsExtension(dot, ".mp3", ".MP3");
        const bool ogg = IsExtension(dot, ".ogg", ".OGG");
        const bool aac = IsExtension(dot, ".aac", ".AAC");
        const bool opus = IsExtension(dot, ".opus", ".OPUS");
        const bool opuz = IsExtension(dot, ".opuz", ".OPUZ");
        const bool msu1 = IsExtension(dot, ".msu", ".MSU");
        if (!mp3 && !ogg && !aac && !opus && !opuz && !msu1)
        {
            SetMessage("Unsupported audio format");
            return false;
        }

        // OpenDSP's streaming codec engine requires OpenDSP firmware mode.
        // The stock firmware-dump mode can still play WAV/BCSTM, but cannot
        // host the bundled compressed-audio engine.
        if (AudioBackend::GetMode() != AudioBackend::Mode::OpenDSP)
        {
            if (m4a) std::remove(convertedM4aPath);
            SetMessage("Compressed audio requires OpenDSP audio mode");
            return false;
        }
        if (!AudioBackend::Initialize())
        {
            if (m4a) std::remove(convertedM4aPath);
            SetMessage("Audio service unavailable");
            return false;
        }
        const Result initResult = opendspAudioInit(1u << 0);
        if (R_FAILED(initResult))
        {
            if (m4a) std::remove(convertedM4aPath);
            SetMessage("Compressed audio engine unavailable");
            return false;
        }
        compressedEngineReady = true;

        opendspAudioConfig config = OPENDSP_AUDIO_CONFIG_INIT;
        const Result openResult = opendspAudioOpen(&compressedStream, playbackPath, &config);
        if (R_FAILED(openResult) || !compressedStream)
        {
            opendspAudioExit();
            compressedEngineReady = false;
            if (m4a) std::remove(convertedM4aPath);
            SetMessage(m4a ? "Could not open M4A AAC stream" :
                (mp3 ? "Could not open MP3 file" : "Could not open audio file"));
            return false;
        }

        const Result playResult = opendspAudioPlay(compressedStream);
        if (R_FAILED(playResult))
        {
            CloseCompressedStream();
            SetMessage("Could not start audio playback");
            return false;
        }

        SetMessage(m4a ? "Playing M4A / AAC" : (mp3 ? "Playing MP3" :
            (ogg ? "Playing Ogg audio" : (aac ? "Playing ADTS AAC" :
            (opus ? "Playing Opus" : (opuz ? "Playing OPUZ" : "Playing MSU-1"))))));
        return true;
    }

    void Update()
    {
        BCSTMStream::Update();
        if (closePending)
        {
            CloseCompressedStream();
            return;
        }
        if (!compressedStream)
            return;

        const opendspAudioState state = opendspAudioGetState(compressedStream);
        if (state == OPENDSP_AUDIO_ERROR)
        {
            const Result error = opendspAudioGetLastError(compressedStream);
            (void)error;
            SetMessage("Audio decoder stopped after an error");
        }
        else if (state == OPENDSP_AUDIO_FINISHED)
        {
            playbackFinished = true;
            SetMessage("Playback finished");
        }
    }

    void SetPaused(bool paused)
    {
        if (BCSTMStream::IsPlaying())
        {
            BCSTMStream::SetPaused(paused);
            return;
        }
        if (!compressedStream)
            return;
        if (paused)
            opendspAudioPause(compressedStream);
        else
            opendspAudioResume(compressedStream);
    }

    void Stop()
    {
        playbackFinished = false;
        BCSTMStream::Stop();
        if (compressedStream)
            CloseCompressedStream();
        else if (compressedEngineReady)
        {
            opendspAudioExit();
            compressedEngineReady = false;
        }
        if (!compressedStream && !closePending)
            std::remove(convertedM4aPath);
    }

    void Shutdown()
    {
        Stop();
    }

    const char* Message()
    {
        return message;
    }

    bool IsFinished()
    {
        return playbackFinished;
    }

    bool SetVolume(float volume)
    {
        if (!compressedStream) return false;
        if (volume < 0.0f) volume = 0.0f;
        if (volume > 1.0f) volume = 1.0f;
        return R_SUCCEEDED(opendspAudioSetVolume(compressedStream, volume));
    }

    bool SeekRelative(bool forward)
    {
        if (!compressedStream) return false;
        opendspAudioInfo info = {};
        info.struct_size = sizeof(info);
        if (R_FAILED(opendspAudioGetInfo(compressedStream, &info))) return false;
        if (info.format == OPENDSP_AUDIO_MP3 || info.format == OPENDSP_AUDIO_AAC)
            return !forward && R_SUCCEEDED(opendspAudioSeek(compressedStream, 0));
        if (!info.duration_known || !info.total_frames) return false;
        const u64 position = opendspAudioGetPosition(compressedStream);
        const u64 step = info.total_frames / 10;
        const u64 target = forward ?
            (position + step > info.total_frames ? info.total_frames : position + step) :
            (position > step ? position - step : 0);
        return R_SUCCEEDED(opendspAudioSeek(compressedStream, target));
    }
}
