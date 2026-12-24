#include "audio_decoder.hpp"
#include "audio_backend.hpp"
#include "bcstm_stream.hpp"

#include <3ds.h>
#include <opendsp.h>
#include <cstdio>
#include <cstring>

#if defined(THREEDSML_HAS_VORBIS)
#include <tremor/ivorbisfile.h>
#endif

#if defined(THREEDSML_HAS_MPG123)
#include <mpg123.h>
#endif

namespace
{
    constexpr int BUFFER_COUNT = 3;
    constexpr unsigned BUFFER_MILLISECONDS = 120;
    ndspWaveBuf waveBuffers[BUFFER_COUNT] = {};
    s16* audioMemory = nullptr;
    unsigned audioMemorySize = 0;
    unsigned samplesPerBuffer = 0;
    unsigned channels = 0;
    bool ndspReady = false;
    bool endOfStream = false;
    char message[96] = "No compressed decoder selected";

#if defined(THREEDSML_HAS_VORBIS)
    OggVorbis_File vorbis = {};
    bool vorbisOpen = false;

    size_t VorbisRead(void* ptr, size_t size, size_t count, void* datasource)
    {
        return std::fread(ptr, size, count, static_cast<FILE*>(datasource));
    }

    int VorbisSeek(void* datasource, ogg_int64_t offset, int whence)
    {
        return std::fseek(static_cast<FILE*>(datasource), static_cast<long>(offset), whence);
    }

    int VorbisClose(void* datasource)
    {
        return std::fclose(static_cast<FILE*>(datasource));
    }

    long VorbisTell(void* datasource)
    {
        return std::ftell(static_cast<FILE*>(datasource));
    }

    ov_callbacks VorbisCallbacks()
    {
        return { VorbisRead, VorbisSeek, VorbisClose, VorbisTell };
    }
#endif

#if defined(THREEDSML_HAS_MPG123)
    mpg123_handle* mpg = nullptr;
#endif

    void ReleaseAudio()
    {
        if (ndspReady)
            ndspChnWaveBufClear(0);
        if (audioMemory)
            linearFree(audioMemory);
        audioMemory = nullptr;
        audioMemorySize = 0;
        std::memset(waveBuffers, 0, sizeof(waveBuffers));
        if (ndspReady)
        {
            AudioBackend::Shutdown();
            ndspReady = false;
        }
    }

    [[maybe_unused]] bool ConfigureAudio(long sampleRate, int channelCount)
    {
        if (sampleRate < 8000 || sampleRate > 48000 ||
            (channelCount != 1 && channelCount != 2))
        {
            std::snprintf(message, sizeof(message), "Unsupported audio format");
            return false;
        }
        channels = static_cast<unsigned>(channelCount);
        samplesPerBuffer = static_cast<unsigned>(sampleRate) * BUFFER_MILLISECONDS / 1000;
        const unsigned bytesPerBuffer = samplesPerBuffer * channels * sizeof(s16);
        audioMemorySize = bytesPerBuffer * BUFFER_COUNT;
        audioMemory = static_cast<s16*>(linearAlloc(audioMemorySize));
        if (!audioMemory)
        {
            std::snprintf(message, sizeof(message), "Not enough decoder memory");
            return false;
        }
        if (!AudioBackend::Initialize())
        {
            ReleaseAudio();
            std::snprintf(message, sizeof(message), "Audio service unavailable");
            return false;
        }
        ndspReady = true;
        ndspChnReset(0);
        ndspChnSetInterp(0, NDSP_INTERP_LINEAR);
        ndspChnSetRate(0, static_cast<float>(sampleRate));
        ndspChnSetFormat(0, channels == 2 ? NDSP_FORMAT_STEREO_PCM16 : NDSP_FORMAT_MONO_PCM16);
        float mix[12] = {};
        mix[0] = 1.0f;
        mix[1] = 1.0f;
        ndspChnSetMix(0, mix);
        for (int index = 0; index < BUFFER_COUNT; ++index)
        {
            waveBuffers[index].data_vaddr = audioMemory + index * samplesPerBuffer * channels;
            waveBuffers[index].nsamples = samplesPerBuffer;
            waveBuffers[index].status = NDSP_WBUF_DONE;
        }
        return true;
    }

#if defined(THREEDSML_HAS_VORBIS)
    bool FillVorbis(ndspWaveBuf& buffer)
    {
        if (endOfStream)
            return false;
        const int bytesWanted = static_cast<int>(buffer.nsamples * channels * sizeof(s16));
        int bytesReadTotal = 0;
        while (bytesReadTotal < bytesWanted)
        {
            const int bytesRead = ov_read(&vorbis,
                reinterpret_cast<char*>(buffer.data_pcm16) + bytesReadTotal,
                bytesWanted - bytesReadTotal, nullptr);
            if (bytesRead <= 0)
            {
                endOfStream = true;
                break;
            }
            bytesReadTotal += bytesRead;
        }
        if (bytesReadTotal == 0)
            return false;
        buffer.nsamples = bytesReadTotal / (channels * sizeof(s16));
        DSP_FlushDataCache(buffer.data_pcm16, bytesReadTotal);
        ndspChnWaveBufAdd(0, &buffer);
        return true;
    }
#endif

#if defined(THREEDSML_HAS_MPG123)
    bool FillMpg(ndspWaveBuf& buffer)
    {
        if (endOfStream)
            return false;
        size_t bytesRead = 0;
        const size_t wanted = buffer.nsamples * channels * sizeof(s16);
        const int result = mpg123_read(mpg, reinterpret_cast<unsigned char*>(buffer.data_pcm16),
            wanted, &bytesRead);
        if (result == MPG123_DONE)
            endOfStream = true;
        if (result != MPG123_OK && result != MPG123_DONE)
            endOfStream = true;
        if (bytesRead == 0)
            return false;
        buffer.nsamples = bytesRead / (channels * sizeof(s16));
        DSP_FlushDataCache(buffer.data_pcm16, bytesRead);
        ndspChnWaveBufAdd(0, &buffer);
        return true;
    }
#endif
}

namespace AudioDecoder
{
    bool Play(const char* path)
    {
        Stop();
        if (!path || !*path)
        {
            std::snprintf(message, sizeof(message), "Invalid audio path");
            return false;
        }
        const char* dot = std::strrchr(path, '.');
        if (!dot)
        {
            std::snprintf(message, sizeof(message), "Unknown audio format");
            return false;
        }
        if (std::strcmp(dot, ".bcstm") == 0 || std::strcmp(dot, ".BCSTM") == 0)
            return BCSTMStream::Play(path, message, sizeof(message));
#if defined(THREEDSML_HAS_VORBIS)
        if (std::strcmp(dot, ".ogg") == 0 || std::strcmp(dot, ".OGG") == 0)
        {
            FILE* file = std::fopen(path, "rb");
            if (!file || ov_open_callbacks(file, &vorbis, nullptr, 0, VorbisCallbacks()) < 0)
            {
                if (file)
                    std::fclose(file);
                std::snprintf(message, sizeof(message), "Invalid Ogg Vorbis file");
                return false;
            }
            vorbisOpen = true;
            vorbis_info* info = ov_info(&vorbis, -1);
            if (!info || !ConfigureAudio(info->rate, info->channels))
            {
                Stop();
                return false;
            }
            endOfStream = false;
            for (int index = 0; index < BUFFER_COUNT; ++index)
                FillVorbis(waveBuffers[index]);
            std::snprintf(message, sizeof(message), "Playing Ogg Vorbis");
            return true;
        }
#endif
#if defined(THREEDSML_HAS_MPG123)
        if (std::strcmp(dot, ".mp3") == 0 || std::strcmp(dot, ".MP3") == 0)
        {
            if (mpg123_init() != MPG123_OK)
            {
                std::snprintf(message, sizeof(message), "MP3 decoder unavailable");
                return false;
            }
            mpg = mpg123_new(nullptr, nullptr);
            if (!mpg || mpg123_open(mpg, path) != MPG123_OK)
            {
                if (mpg)
                    mpg123_delete(mpg);
                mpg = nullptr;
                mpg123_exit();
                std::snprintf(message, sizeof(message), "Invalid MP3 file");
                return false;
            }
            long rate = 0;
            int encoding = 0;
            int channelCount = 0;
            if (mpg123_getformat(mpg, &rate, &channelCount, &encoding) != MPG123_OK ||
                (encoding & MPG123_ENC_SIGNED_16) == 0 || !ConfigureAudio(rate, channelCount))
            {
                Stop();
                return false;
            }
            endOfStream = false;
            for (int index = 0; index < BUFFER_COUNT; ++index)
                FillMpg(waveBuffers[index]);
            std::snprintf(message, sizeof(message), "Playing MP3");
            return true;
        }
#endif
        std::snprintf(message, sizeof(message),
            "Decoder not installed for this format");
        return false;
    }

    void Update()
    {
        BCSTMStream::Update();
        if (!ndspReady || endOfStream)
            return;
        for (int index = 0; index < BUFFER_COUNT; ++index)
        {
            if (waveBuffers[index].status != NDSP_WBUF_DONE)
                continue;
#if defined(THREEDSML_HAS_VORBIS)
            if (vorbisOpen && FillVorbis(waveBuffers[index]))
                continue;
#endif
#if defined(THREEDSML_HAS_MPG123)
            if (mpg && FillMpg(waveBuffers[index]))
                continue;
#endif
        }
    }

    void SetPaused(bool paused)
    {
        if (BCSTMStream::IsPlaying())
            BCSTMStream::SetPaused(paused);
        else if (ndspReady)
            ndspChnSetPaused(0, paused);
    }

    void Stop()
    {
        BCSTMStream::Stop();
#if defined(THREEDSML_HAS_VORBIS)
        if (vorbisOpen)
        {
            ov_clear(&vorbis);
            vorbisOpen = false;
        }
#endif
#if defined(THREEDSML_HAS_MPG123)
        if (mpg)
        {
            mpg123_close(mpg);
            mpg123_delete(mpg);
            mpg = nullptr;
            mpg123_exit();
        }
#endif
        ReleaseAudio();
    }

    void Shutdown()
    {
        Stop();
    }

    const char* Message()
    {
        return message;
    }
}
