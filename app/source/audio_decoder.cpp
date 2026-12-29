#include "audio_decoder.hpp"
#include "audio_backend.hpp"
#include "bcstm_stream.hpp"
#include "m4a_adapter.hpp"

#define MINIMP3_ONLY_MP3
#define MINIMP3_IMPLEMENTATION
#include "minimp3_ex.h"

#include <3ds.h>
#include <opendsp/audio.h>
#include <cstdio>
#include <climits>
#include <cstring>

namespace
{
    opendspAudioStream* compressedStream = nullptr;
    bool compressedEngineReady = false;
    bool closePending = false;
    bool playbackFinished = false;
    char message[96] = "No audio selected";
    const char* convertedM4aPath = "sdmc:/3ds/3DSML/music/.current-m4a-playback.aac";
    constexpr unsigned AAC_BUFFER_COUNT = 3;
    constexpr unsigned AAC_FRAME_CAPACITY = 1024;
    opendspAacDecoder* standaloneAac = nullptr;
    FILE* standaloneAacFile = nullptr;
    ndspWaveBuf standaloneAacBuffers[AAC_BUFFER_COUNT] = {};
    s16* standaloneAacPcm[AAC_BUFFER_COUNT] = {};
    unsigned char standaloneAacInput[8192] = {};
    bool standaloneAacActive = false;
    bool standaloneAacEof = false;
    bool standaloneAacFormatReady = false;
    u32 standaloneAacRate = 0;
    u16 standaloneAacChannels = 0;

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

    void StopStandaloneAac()
    {
        if (standaloneAacActive)
        {
            ndspChnWaveBufClear(0);
            ndspChnReset(0);
        }
        if (standaloneAacFile)
        {
            std::fclose(standaloneAacFile);
            standaloneAacFile = nullptr;
        }
        if (standaloneAac)
        {
            opendspAacClose(standaloneAac);
            standaloneAac = nullptr;
        }
        for (unsigned i = 0; i < AAC_BUFFER_COUNT; ++i)
        {
            if (standaloneAacPcm[i]) linearFree(standaloneAacPcm[i]);
            standaloneAacPcm[i] = nullptr;
            std::memset(&standaloneAacBuffers[i], 0, sizeof(ndspWaveBuf));
        }
        standaloneAacActive = false;
        standaloneAacEof = false;
        standaloneAacFormatReady = false;
        standaloneAacRate = 0;
        standaloneAacChannels = 0;
        std::remove(convertedM4aPath);
    }

    bool QueueStandaloneAacFrame(unsigned index)
    {
        if (!standaloneAacFile || !standaloneAac || index >= AAC_BUFFER_COUNT)
            return false;
        unsigned char* input = standaloneAacInput;
        const size_t got = std::fread(input, 1, 7, standaloneAacFile);
        if (!got)
        {
            standaloneAacEof = true;
            return false;
        }
        if (got != 7 || input[0] != 0xFF || (input[1] & 0xF6) != 0xF0)
        {
            standaloneAacEof = true;
            SetMessage("Invalid M4A AAC frame");
            return false;
        }
        const unsigned headerSize = (input[1] & 1u) ? 7u : 9u;
        if (headerSize > 7)
        {
            if (std::fread(input + 7, 1, headerSize - 7, standaloneAacFile) != headerSize - 7)
            {
                standaloneAacEof = true;
                SetMessage("Truncated M4A AAC header");
                return false;
            }
        }
        const unsigned frameSize = ((input[3] & 3u) << 11) |
            (input[4] << 3) | (input[5] >> 5);
        if (frameSize < headerSize || frameSize > sizeof(standaloneAacInput))
        {
            standaloneAacEof = true;
            SetMessage("Invalid M4A AAC frame size");
            return false;
        }
        if (std::fread(input + headerSize, 1, frameSize - headerSize,
            standaloneAacFile) != frameSize - headerSize)
        {
            standaloneAacEof = true;
            SetMessage("Truncated M4A AAC frame");
            return false;
        }

        size_t consumed = 0, frames = 0;
        opendspAacInfo info = {};
        const Result decoded = opendspAacDecode(standaloneAac, input, frameSize,
            &consumed, standaloneAacPcm[index], AAC_FRAME_CAPACITY, &frames, &info);
        if (R_FAILED(decoded) || !frames || !info.sample_rate ||
            (info.channels != 1 && info.channels != 2) || frames > AAC_FRAME_CAPACITY)
        {
            standaloneAacEof = true;
            SetMessage("M4A AAC decode failed");
            return false;
        }

        if (!standaloneAacFormatReady || standaloneAacRate != info.sample_rate ||
            standaloneAacChannels != info.channels)
        {
            standaloneAacRate = info.sample_rate;
            standaloneAacChannels = info.channels;
            ndspChnSetFormat(0, info.channels == 1 ?
                NDSP_FORMAT_MONO_PCM16 : NDSP_FORMAT_STEREO_PCM16);
            ndspChnSetRate(0, static_cast<float>(info.sample_rate));
            ndspChnSetInterp(0, NDSP_INTERP_LINEAR);
            float mix[12] = {};
            mix[0] = mix[1] = 0.8f;
            ndspChnSetMix(0, mix);
            standaloneAacFormatReady = true;
        }

        ndspWaveBuf& wave = standaloneAacBuffers[index];
        std::memset(&wave, 0, sizeof(wave));
        wave.data_vaddr = standaloneAacPcm[index];
        wave.nsamples = static_cast<u32>(frames);
        wave.looping = false;
        DSP_FlushDataCache(standaloneAacPcm[index],
            frames * info.channels * sizeof(s16));
        ndspChnWaveBufAdd(0, &wave);
        return true;
    }

    void UpdateStandaloneAac()
    {
        if (!standaloneAacActive) return;
        for (unsigned i = 0; i < AAC_BUFFER_COUNT && !standaloneAacEof; ++i)
        {
            const u8 status = standaloneAacBuffers[i].status;
            if (status == NDSP_WBUF_FREE || status == NDSP_WBUF_DONE)
                QueueStandaloneAacFrame(i);
        }
        if (standaloneAacEof)
        {
            bool drained = true;
            for (unsigned i = 0; i < AAC_BUFFER_COUNT; ++i)
            {
                const u8 status = standaloneAacBuffers[i].status;
                if (status == NDSP_WBUF_QUEUED || status == NDSP_WBUF_PLAYING)
                    drained = false;
            }
            if (drained)
            {
                playbackFinished = true;
                SetMessage("Playback finished");
            }
        }
    }

    bool StartStandaloneAac()
    {
        if (!AudioBackend::Initialize())
        {
            std::remove(convertedM4aPath);
            SetMessage("DSP audio output is unavailable");
            return false;
        }
        standaloneAacFile = std::fopen(convertedM4aPath, "rb");
        if (!standaloneAacFile)
        {
            std::remove(convertedM4aPath);
            SetMessage("Could not open converted M4A audio");
            return false;
        }
        opendspAacConfig config = {};
        config.struct_size = sizeof(config);
        config.backend = OPENDSP_AAC_BACKEND_ARM11;
        config.flags = 0;
        if (R_FAILED(opendspAacOpen(&standaloneAac, &config)) || !standaloneAac)
        {
            std::fclose(standaloneAacFile);
            standaloneAacFile = nullptr;
            std::remove(convertedM4aPath);
            SetMessage("ARM11 AAC decoder unavailable");
            return false;
        }
        for (unsigned i = 0; i < AAC_BUFFER_COUNT; ++i)
        {
            standaloneAacPcm[i] = static_cast<s16*>(
                linearAlloc(AAC_FRAME_CAPACITY * 2 * sizeof(s16)));
            if (!standaloneAacPcm[i])
            {
                StopStandaloneAac();
                SetMessage("Not enough memory for M4A playback");
                return false;
            }
            std::memset(standaloneAacPcm[i], 0, AAC_FRAME_CAPACITY * 2 * sizeof(s16));
        }
        ndspChnWaveBufClear(0);
        ndspChnReset(0);
        standaloneAacActive = true;
        standaloneAacEof = false;
        standaloneAacFormatReady = false;
        playbackFinished = false;
        for (unsigned i = 0; i < AAC_BUFFER_COUNT && !standaloneAacEof; ++i)
            QueueStandaloneAacFrame(i);
        SetMessage("Playing M4A / AAC (ARM11)");
        return true;
    }

    constexpr unsigned MP3_BUFFER_COUNT = 3;
    constexpr unsigned MP3_PCM_CAPACITY = MINIMP3_MAX_SAMPLES_PER_FRAME;
    mp3dec_ex_t softwareMp3 = {};
    mp3dec_io_t softwareMp3Io = {};
    FILE* softwareMp3File = nullptr;
    ndspWaveBuf softwareMp3Buffers[MP3_BUFFER_COUNT] = {};
    s16* softwareMp3Pcm[MP3_BUFFER_COUNT] = {};
    bool softwareMp3Active = false;
    bool softwareMp3Eof = false;
    bool softwareMp3FormatReady = false;
    u32 softwareMp3Rate = 0;
    u16 softwareMp3Channels = 0;

    size_t SoftwareMp3Read(void* buffer, size_t size, void* userData)
    {
        FILE* file = static_cast<FILE*>(userData);
        return file ? std::fread(buffer, 1, size, file) : 0;
    }

    int SoftwareMp3Seek(uint64_t position, void* userData)
    {
        FILE* file = static_cast<FILE*>(userData);
        if (!file || position > static_cast<uint64_t>(LONG_MAX)) return -1;
        return std::fseek(file, static_cast<long>(position), SEEK_SET);
    }

    void StopSoftwareMp3()
    {
        if (softwareMp3Active)
        {
            ndspChnWaveBufClear(0);
            ndspChnReset(0);
        }
        if (softwareMp3File)
        {
            mp3dec_ex_close(&softwareMp3);
            std::fclose(softwareMp3File);
            softwareMp3File = nullptr;
        }
        for (unsigned i = 0; i < MP3_BUFFER_COUNT; ++i)
        {
            if (softwareMp3Pcm[i]) linearFree(softwareMp3Pcm[i]);
            softwareMp3Pcm[i] = nullptr;
            std::memset(&softwareMp3Buffers[i], 0, sizeof(ndspWaveBuf));
        }
        softwareMp3Active = false;
        softwareMp3Eof = false;
        softwareMp3FormatReady = false;
        softwareMp3Rate = 0;
        softwareMp3Channels = 0;
    }

    bool QueueSoftwareMp3Frame(unsigned index)
    {
        if (!softwareMp3Active || softwareMp3Eof || index >= MP3_BUFFER_COUNT)
            return false;
        const size_t samples = mp3dec_ex_read(&softwareMp3,
            reinterpret_cast<mp3d_sample_t*>(softwareMp3Pcm[index]), MP3_PCM_CAPACITY);
        if (!samples)
        {
            softwareMp3Eof = true;
            if (softwareMp3.last_error)
                SetMessage("MP3 decoder reached an audio error");
            return false;
        }
        const unsigned channels = static_cast<unsigned>(softwareMp3.info.channels);
        const unsigned rate = static_cast<unsigned>(softwareMp3.info.hz);
        if ((channels != 1 && channels != 2) || !rate || samples % channels)
        {
            softwareMp3Eof = true;
            SetMessage("Unsupported MP3 stream format");
            return false;
        }
        if (!softwareMp3FormatReady || softwareMp3Rate != rate ||
            softwareMp3Channels != channels)
        {
            softwareMp3Rate = rate;
            softwareMp3Channels = static_cast<u16>(channels);
            ndspChnSetFormat(0, channels == 1 ?
                NDSP_FORMAT_MONO_PCM16 : NDSP_FORMAT_STEREO_PCM16);
            ndspChnSetRate(0, static_cast<float>(rate));
            ndspChnSetInterp(0, NDSP_INTERP_LINEAR);
            float mix[12] = {};
            mix[0] = mix[1] = 0.8f;
            ndspChnSetMix(0, mix);
            softwareMp3FormatReady = true;
        }
        ndspWaveBuf& wave = softwareMp3Buffers[index];
        std::memset(&wave, 0, sizeof(wave));
        wave.data_vaddr = softwareMp3Pcm[index];
        wave.nsamples = static_cast<u32>(samples / channels);
        wave.looping = false;
        DSP_FlushDataCache(softwareMp3Pcm[index], samples * sizeof(s16));
        ndspChnWaveBufAdd(0, &wave);
        return true;
    }

    void UpdateSoftwareMp3()
    {
        if (!softwareMp3Active) return;
        for (unsigned i = 0; i < MP3_BUFFER_COUNT && !softwareMp3Eof; ++i)
        {
            const u8 status = softwareMp3Buffers[i].status;
            if (status == NDSP_WBUF_FREE || status == NDSP_WBUF_DONE)
                QueueSoftwareMp3Frame(i);
        }
        if (softwareMp3Eof)
        {
            bool drained = true;
            for (unsigned i = 0; i < MP3_BUFFER_COUNT; ++i)
            {
                const u8 status = softwareMp3Buffers[i].status;
                if (status == NDSP_WBUF_QUEUED || status == NDSP_WBUF_PLAYING)
                    drained = false;
            }
            if (drained)
            {
                playbackFinished = true;
                SetMessage("Playback finished");
            }
        }
    }

    bool StartSoftwareMp3(const char* path)
    {
        if (!AudioBackend::Initialize())
        {
            SetMessage("DSP audio output is unavailable");
            return false;
        }
        softwareMp3File = std::fopen(path, "rb");
        if (!softwareMp3File)
        {
            SetMessage("Could not open MP3 file");
            return false;
        }
        softwareMp3Io.read = SoftwareMp3Read;
        softwareMp3Io.read_data = softwareMp3File;
        softwareMp3Io.seek = SoftwareMp3Seek;
        softwareMp3Io.seek_data = softwareMp3File;
        const int opened = mp3dec_ex_open_cb(&softwareMp3, &softwareMp3Io,
            MP3D_SEEK_TO_BYTE | MP3D_DO_NOT_SCAN);
        if (opened != 0)
        {
            std::fclose(softwareMp3File);
            softwareMp3File = nullptr;
            SetMessage("Could not initialize MP3 decoder");
            return false;
        }
        for (unsigned i = 0; i < MP3_BUFFER_COUNT; ++i)
        {
            softwareMp3Pcm[i] = static_cast<s16*>(
                linearAlloc(MP3_PCM_CAPACITY * sizeof(s16)));
            if (!softwareMp3Pcm[i])
            {
                StopSoftwareMp3();
                SetMessage("Not enough memory for MP3 playback");
                return false;
            }
        }
        ndspChnWaveBufClear(0);
        ndspChnReset(0);
        softwareMp3Active = true;
        softwareMp3Eof = false;
        softwareMp3FormatReady = false;
        playbackFinished = false;
        for (unsigned i = 0; i < MP3_BUFFER_COUNT && !softwareMp3Eof; ++i)
            QueueSoftwareMp3Frame(i);
        if (softwareMp3Eof && !softwareMp3FormatReady)
        {
            StopSoftwareMp3();
            SetMessage("No decodable MP3 audio frames found");
            return false;
        }
        SetMessage("Playing MP3 (software decoder)");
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

        // Original 3DS cannot use OpenDSP. M4A/AAC-LC has an ARM11 decoder
        // path that feeds NDSP, so it remains playable with the normal DSP dump.
        if (m4a && AudioBackend::GetMode() == AudioBackend::Mode::FirmwareDump)
            return StartStandaloneAac();
        if (mp3 && AudioBackend::GetMode() == AudioBackend::Mode::FirmwareDump)
            return StartSoftwareMp3(path);
        if (AudioBackend::GetMode() != AudioBackend::Mode::OpenDSP)
        {
            if (m4a) std::remove(convertedM4aPath);
            SetMessage("M4A needs DSP audio output; compressed formats need OpenDSP");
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
        if (softwareMp3Active)
        {
            UpdateSoftwareMp3();
            return;
        }
        if (standaloneAacActive)
        {
            UpdateStandaloneAac();
            return;
        }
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
        if (softwareMp3Active)
        {
            ndspChnSetPaused(0, paused);
            return;
        }
        if (standaloneAacActive)
        {
            ndspChnSetPaused(0, paused);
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
        if (softwareMp3Active || softwareMp3File)
            StopSoftwareMp3();
        if (standaloneAacActive || standaloneAacFile || standaloneAac)
            StopStandaloneAac();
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
        if (volume < 0.0f) volume = 0.0f;
        if (volume > 1.0f) volume = 1.0f;
        if (softwareMp3Active)
        {
            float mix[12] = {};
            mix[0] = mix[1] = volume;
            ndspChnSetMix(0, mix);
            return true;
        }
        if (standaloneAacActive)
        {
            float mix[12] = {};
            mix[0] = mix[1] = volume;
            ndspChnSetMix(0, mix);
            return true;
        }
        if (!compressedStream) return false;
        return R_SUCCEEDED(opendspAudioSetVolume(compressedStream, volume));
    }

    bool SeekRelative(bool forward)
    {
        if (softwareMp3Active && !forward)
        {
            ndspChnWaveBufClear(0);
            for (unsigned i = 0; i < MP3_BUFFER_COUNT; ++i)
                std::memset(&softwareMp3Buffers[i], 0, sizeof(ndspWaveBuf));
            if (mp3dec_ex_seek(&softwareMp3, 0) != 0) return false;
            softwareMp3Eof = false;
            playbackFinished = false;
            for (unsigned i = 0; i < MP3_BUFFER_COUNT && !softwareMp3Eof; ++i)
                QueueSoftwareMp3Frame(i);
            return true;
        }
        if (standaloneAacActive && !forward && standaloneAacFile && standaloneAac)
        {
            ndspChnWaveBufClear(0);
            std::rewind(standaloneAacFile);
            opendspAacReset(standaloneAac);
            standaloneAacEof = false;
            playbackFinished = false;
            for (unsigned i = 0; i < AAC_BUFFER_COUNT; ++i)
                std::memset(&standaloneAacBuffers[i], 0, sizeof(ndspWaveBuf));
            UpdateStandaloneAac();
            return true;
        }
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
