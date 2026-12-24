#include "bcstm_stream.hpp"
#include "audio_backend.hpp"

#include <3ds.h>
#include <cstdio>
#include <cstring>
#include <sys/stat.h>

namespace
{
    constexpr unsigned CHANNEL_LIMIT = 2;
    constexpr unsigned BUFFER_COUNT = 3;
    constexpr unsigned FILE_LIMIT = 16 * 1024 * 1024;
    constexpr unsigned BLOCK_LIMIT = 0x10000;
    constexpr unsigned BLOCK_COUNT_LIMIT = 65536;

    struct StreamInfo
    {
        u8 encoding = 0;
        u8 looping = 0;
        u8 channels = 0;
        u32 sampleRate = 0;
        u32 loopStart = 0;
        u32 loopEnd = 0;
        u32 blockCount = 0;
        u32 blockSize = 0;
        u32 blockSamples = 0;
        u32 lastBlockSize = 0;
        u32 lastBlockSamples = 0;
        u32 lastBlockPaddedSize = 0;
    };

    FILE* streamFile = nullptr;
    StreamInfo streamInfo = {};
    u32 dataOffset = 0;
    u32 fileSize = 0;
    u32 currentBlock = 0;
    u32 loopStartBlock = 0;
    u32 loopEndBlock = 0;
    bool backendReady = false;
    bool draining = false;
    bool playing = false;
    bool paused = false;
    unsigned bufferCursor = 0;
    ndspWaveBuf waveBuffers[CHANNEL_LIMIT][BUFFER_COUNT] = {};
    u8* bufferMemory[CHANNEL_LIMIT][BUFFER_COUNT] = {};
    u16 coefficients[CHANNEL_LIMIT][16] = {};
    ndspAdpcmData startContexts[CHANNEL_LIMIT] = {};
    ndspAdpcmData loopContexts[CHANNEL_LIMIT] = {};

    void SetMessage(char* output, unsigned size, const char* value)
    {
        if (output && size)
            std::snprintf(output, size, "%s", value);
    }

    u16 U16(const u8* p)
    {
        return static_cast<u16>(p[0] | (static_cast<u16>(p[1]) << 8));
    }

    u32 U32(const u8* p)
    {
        return static_cast<u32>(p[0]) |
            (static_cast<u32>(p[1]) << 8) |
            (static_cast<u32>(p[2]) << 16) |
            (static_cast<u32>(p[3]) << 24);
    }

    bool ReadAt(FILE* file, u32 offset, void* output, size_t size)
    {
        if (!file || !output || offset > fileSize || size > fileSize - offset)
            return false;
        if (std::fseek(file, static_cast<long>(offset), SEEK_SET) != 0)
            return false;
        return std::fread(output, 1, size, file) == size;
    }

    bool ReadU32At(FILE* file, u32 offset, u32* value)
    {
        u8 bytes[4] = {};
        if (!ReadAt(file, offset, bytes, sizeof(bytes)))
            return false;
        *value = U32(bytes);
        return true;
    }

    bool Parse(FILE* file)
    {
        u8 header[0x40] = {};
        if (!ReadAt(file, 0, header, sizeof(header)) ||
            std::memcmp(header, "CSTM", 4) != 0 ||
            U16(header + 4) != 0xFEFF ||
            U16(header + 6) < 0x40)
            return false;

        const u32 declaredSize = U32(header + 0x0C);
        const u16 sectionCount = U16(header + 0x10);
        if (declaredSize < 0x40 || declaredSize > fileSize ||
            sectionCount < 2 || sectionCount > 8 ||
            U16(header + 6) < 0x14 + sectionCount * 12)
            return false;
        fileSize = declaredSize;

        u32 infoOffset = 0;
        u32 infoSectionSize = 0;
        u32 dataBlockOffset = 0;
        u32 dataSectionSize = 0;
        for (unsigned i = 0; i < sectionCount; ++i)
        {
            u8 ref[12] = {};
            if (!ReadAt(file, 0x14 + i * 12, ref, sizeof(ref)))
                return false;
            const u16 type = U16(ref);
            const u32 offset = U32(ref + 4);
            const u32 size = U32(ref + 8);
            if (offset > declaredSize || size > declaredSize - offset || size < 8)
                return false;
            if (type == 0x4000) { infoOffset = offset; infoSectionSize = size; }
            else if (type == 0x4002) { dataBlockOffset = offset; dataSectionSize = size; }
        }
        if (!infoOffset || !dataBlockOffset)
            return false;

        u8 infoHeader[8] = {};
        if (!ReadAt(file, infoOffset, infoHeader, sizeof(infoHeader)) ||
            std::memcmp(infoHeader, "INFO", 4) != 0)
            return false;
        const u32 infoSize = U32(infoHeader + 4);
        if (infoSize < 0x40 || infoSize > infoSectionSize ||
            infoSize > declaredSize - infoOffset)
            return false;
        const u32 infoBase = infoOffset + 8;

        u8 streamRef[8] = {};
        u8 channelTableRef[8] = {};
        if (!ReadAt(file, infoOffset + 8, streamRef, sizeof(streamRef)) ||
            !ReadAt(file, infoOffset + 24, channelTableRef, sizeof(channelTableRef)) ||
            U16(streamRef) != 0x4100 || U16(channelTableRef) != 0x0101)
            return false;
        const u64 streamInfoOffset64 = static_cast<u64>(infoBase) + U32(streamRef + 4);
        const u64 channelTableOffset64 = static_cast<u64>(infoBase) + U32(channelTableRef + 4);
        if (streamInfoOffset64 + 0x38 > static_cast<u64>(infoOffset) + infoSize ||
            channelTableOffset64 + 4 > static_cast<u64>(infoOffset) + infoSize)
            return false;
        const u32 streamInfoOffset = static_cast<u32>(streamInfoOffset64);
        const u32 channelTableOffset = static_cast<u32>(channelTableOffset64);
        u8 stream[0x38] = {};
        if (!ReadAt(file, streamInfoOffset, stream, sizeof(stream)))
            return false;

        streamInfo.encoding = stream[0];
        streamInfo.looping = stream[1];
        streamInfo.channels = stream[2];
        streamInfo.sampleRate = U32(stream + 4);
        streamInfo.loopStart = U32(stream + 8);
        streamInfo.loopEnd = U32(stream + 12);
        streamInfo.blockCount = U32(stream + 16);
        streamInfo.blockSize = U32(stream + 20);
        streamInfo.blockSamples = U32(stream + 24);
        streamInfo.lastBlockSize = U32(stream + 28);
        streamInfo.lastBlockSamples = U32(stream + 32);
        streamInfo.lastBlockPaddedSize = U32(stream + 36);

        if (streamInfo.encoding > 2 || streamInfo.channels == 0 ||
            streamInfo.channels > CHANNEL_LIMIT ||
            streamInfo.sampleRate < 8000 || streamInfo.sampleRate > 48000 ||
            streamInfo.blockCount == 0 || streamInfo.blockCount > BLOCK_COUNT_LIMIT ||
            streamInfo.blockSize == 0 || streamInfo.blockSize > BLOCK_LIMIT ||
            streamInfo.blockSamples == 0 ||
            streamInfo.lastBlockSamples == 0 ||
            streamInfo.lastBlockSamples > streamInfo.blockSamples ||
            streamInfo.lastBlockSize == 0 ||
            streamInfo.lastBlockSize > streamInfo.blockSize ||
            streamInfo.lastBlockPaddedSize < streamInfo.lastBlockSize ||
            streamInfo.lastBlockPaddedSize > streamInfo.blockSize)
            return false;

        const u64 expectedBlockBytes = streamInfo.encoding == 0
            ? streamInfo.blockSamples
            : (streamInfo.encoding == 1 ? static_cast<u64>(streamInfo.blockSamples) * 2u
                                        : ((static_cast<u64>(streamInfo.blockSamples) + 13u) / 14u) * 8u);
        if (expectedBlockBytes > streamInfo.blockSize ||
            static_cast<u64>(streamInfo.blockCount - 1) * streamInfo.blockSamples +
                streamInfo.lastBlockSamples > 0xFFFFFFFFull)
            return false;

        u32 channelCount = 0;
        if (!ReadU32At(file, channelTableOffset, &channelCount) ||
            channelCount != streamInfo.channels ||
            static_cast<u64>(channelTableOffset) + 4 +
                static_cast<u64>(channelCount) * 8 > static_cast<u64>(infoOffset) + infoSize)
            return false;
        for (unsigned ch = 0; ch < streamInfo.channels; ++ch)
        {
            u8 entry[8] = {};
            if (!ReadAt(file, channelTableOffset + 4 + ch * 8, entry, sizeof(entry)))
                return false;
            const u64 nestedRefOffset64 = static_cast<u64>(channelTableOffset) + U32(entry + 4);
            if (nestedRefOffset64 + 8 > static_cast<u64>(infoOffset) + infoSize)
                return false;
            const u32 nestedRefOffset = static_cast<u32>(nestedRefOffset64);
            u8 nestedRef[8] = {};
            if (!ReadAt(file, nestedRefOffset, nestedRef, sizeof(nestedRef)))
                return false;
            const u64 channelInfoOffset64 = static_cast<u64>(nestedRefOffset) + U32(nestedRef + 4);
            if (channelInfoOffset64 + (streamInfo.encoding == 2 ? 0x2C : 0) >
                static_cast<u64>(infoOffset) + infoSize)
                return false;
            const u32 channelInfoOffset = static_cast<u32>(channelInfoOffset64);
            if (streamInfo.encoding == 2)
            {
                if (U16(nestedRef) != 0x0300)
                    return false;
                u8 dspInfo[0x2C] = {};
                if (!ReadAt(file, channelInfoOffset, dspInfo, sizeof(dspInfo)))
                    return false;
                for (unsigned c = 0; c < 16; ++c)
                    coefficients[ch][c] = U16(dspInfo + c * 2);
                std::memcpy(&startContexts[ch], dspInfo + 0x20, sizeof(ndspAdpcmData));
                std::memcpy(&loopContexts[ch], dspInfo + 0x26, sizeof(ndspAdpcmData));
            }
        }

        u8 dataHeader[8] = {};
        if (!ReadAt(file, dataBlockOffset, dataHeader, sizeof(dataHeader)) ||
            std::memcmp(dataHeader, "DATA", 4) != 0 ||
            U32(dataHeader + 4) < 0x20 ||
            U32(dataHeader + 4) > dataSectionSize)
            return false;
        const u32 dataBlockSize = U32(dataHeader + 4);
        dataOffset = dataBlockOffset + 0x20;
        const u64 dataBytes = static_cast<u64>(streamInfo.blockCount - 1) *
            streamInfo.blockSize * streamInfo.channels +
            static_cast<u64>(streamInfo.lastBlockPaddedSize) * streamInfo.channels;
        if (dataOffset > declaredSize || dataBytes > declaredSize - dataOffset ||
            dataSectionSize < 0x20 || dataBytes > dataSectionSize - 0x20 ||
            dataBlockSize < 0x20 || dataBytes > dataBlockSize - 0x20)
            return false;

        const u64 totalSamples = static_cast<u64>(streamInfo.blockCount - 1) *
            streamInfo.blockSamples + streamInfo.lastBlockSamples;
        loopStartBlock = streamInfo.loopStart / streamInfo.blockSamples;
        loopEndBlock = streamInfo.loopEnd == 0 ? streamInfo.blockCount :
            static_cast<u32>((static_cast<u64>(streamInfo.loopEnd) +
                streamInfo.blockSamples - 1) / streamInfo.blockSamples);
        if (streamInfo.looping &&
            (streamInfo.loopStart >= streamInfo.loopEnd ||
             streamInfo.loopEnd > totalSamples ||
             loopStartBlock >= streamInfo.blockCount ||
             loopEndBlock > streamInfo.blockCount))
            return false;
        if (streamInfo.looping && streamInfo.loopStart % streamInfo.blockSamples != 0)
            streamInfo.looping = 0; // avoid resuming from a non-block-aligned ADPCM context
        return true;
    }

    void Release()
    {
        if (backendReady)
        {
            for (unsigned ch = 0; ch < CHANNEL_LIMIT; ++ch)
                ndspChnWaveBufClear(ch);
        }
        for (unsigned ch = 0; ch < CHANNEL_LIMIT; ++ch)
            for (unsigned b = 0; b < BUFFER_COUNT; ++b)
            {
                if (bufferMemory[ch][b])
                    linearFree(bufferMemory[ch][b]);
                bufferMemory[ch][b] = nullptr;
                std::memset(&waveBuffers[ch][b], 0, sizeof(ndspWaveBuf));
            }
        if (streamFile)
            std::fclose(streamFile);
        streamFile = nullptr;
        if (backendReady)
            AudioBackend::Shutdown();
        backendReady = false;
        playing = false;
        paused = false;
        draining = false;
        currentBlock = 0;
        dataOffset = 0;
        fileSize = 0;
        streamInfo = {};
        bufferCursor = 0;
    }

    bool Configure()
    {
        if (!AudioBackend::Initialize())
            return false;
        backendReady = true;
        for (unsigned ch = 0; ch < streamInfo.channels; ++ch)
        {
            ndspChnReset(ch);
            ndspChnSetInterp(ch, NDSP_INTERP_LINEAR);
            ndspChnSetRate(ch, static_cast<float>(streamInfo.sampleRate));
            int format = NDSP_FORMAT_MONO_PCM16;
            if (streamInfo.encoding == 0) format = NDSP_FORMAT_MONO_PCM8;
            else if (streamInfo.encoding == 2) format = NDSP_FORMAT_ADPCM;
            ndspChnSetFormat(ch, format);
            float mix[12] = {};
            if (streamInfo.channels == 1)
                mix[0] = mix[1] = 1.0f;
            else
                mix[ch] = 1.0f;
            ndspChnSetMix(ch, mix);
            if (streamInfo.encoding == 2)
                ndspChnSetAdpcmCoefs(ch, coefficients[ch]);
            for (unsigned b = 0; b < BUFFER_COUNT; ++b)
            {
                bufferMemory[ch][b] = static_cast<u8*>(linearAlloc(streamInfo.blockSize));
                if (!bufferMemory[ch][b])
                    return false;
                waveBuffers[ch][b].status = NDSP_WBUF_DONE;
            }
        }
        return true;
    }

    bool FillBuffer(unsigned bufferIndex)
    {
        if (streamInfo.looping && currentBlock >= loopEndBlock)
            currentBlock = loopStartBlock;
        if (!streamFile || currentBlock >= streamInfo.blockCount)
            return false;
        const u32 bytesPerChannel = currentBlock == streamInfo.blockCount - 1
            ? streamInfo.lastBlockPaddedSize : streamInfo.blockSize;
        u32 sampleCount = currentBlock == streamInfo.blockCount - 1
            ? streamInfo.lastBlockSamples : streamInfo.blockSamples;
        if (streamInfo.looping && currentBlock + 1 == loopEndBlock &&
            streamInfo.loopEnd % streamInfo.blockSamples != 0)
        {
            const u32 loopBlockStart = currentBlock * streamInfo.blockSamples;
            if (streamInfo.loopEnd > loopBlockStart)
                sampleCount = streamInfo.loopEnd - loopBlockStart;
        }
        for (unsigned ch = 0; ch < streamInfo.channels; ++ch)
        {
            const u64 offset = static_cast<u64>(dataOffset) +
                (static_cast<u64>(currentBlock) * streamInfo.blockSize *
                    streamInfo.channels) +
                static_cast<u64>(ch) * streamInfo.blockSize;
            if (offset > fileSize || bytesPerChannel > fileSize - offset ||
                std::fseek(streamFile, static_cast<long>(offset), SEEK_SET) != 0 ||
                std::fread(bufferMemory[ch][bufferIndex], 1, bytesPerChannel, streamFile) != bytesPerChannel)
                return false;

            ndspWaveBuf& wave = waveBuffers[ch][bufferIndex];
            std::memset(&wave, 0, sizeof(wave));
            wave.nsamples = sampleCount;
            if (streamInfo.encoding == 2)
            {
                wave.data_adpcm = bufferMemory[ch][bufferIndex];
                if (currentBlock == 0)
                    wave.adpcm_data = &startContexts[ch];
                else if (streamInfo.looping && currentBlock == loopStartBlock)
                    wave.adpcm_data = &loopContexts[ch];
            }
            else
                wave.data_vaddr = bufferMemory[ch][bufferIndex];
            DSP_FlushDataCache(bufferMemory[ch][bufferIndex], bytesPerChannel);
        }
        for (unsigned ch = 0; ch < streamInfo.channels; ++ch)
            ndspChnWaveBufAdd(ch, &waveBuffers[ch][bufferIndex]);
        ++currentBlock;
        return true;
    }

    bool AllBuffersDone()
    {
        for (unsigned ch = 0; ch < streamInfo.channels; ++ch)
            for (unsigned b = 0; b < BUFFER_COUNT; ++b)
                if (waveBuffers[ch][b].status != NDSP_WBUF_DONE)
                    return false;
        return true;
    }
}

namespace BCSTMStream
{
    bool Play(const char* path, char* message, unsigned messageSize)
    {
        Stop();
        if (!path || !*path)
        {
            SetMessage(message, messageSize, "Invalid BCSTM path");
            return false;
        }
        struct stat info = {};
        if (stat(path, &info) != 0 || info.st_size < 0x40 ||
            info.st_size > static_cast<off_t>(FILE_LIMIT))
        {
            SetMessage(message, messageSize, "BCSTM file size is invalid");
            return false;
        }
        fileSize = static_cast<u32>(info.st_size);
        streamFile = std::fopen(path, "rb");
        if (!streamFile || !Parse(streamFile))
        {
            Release();
            SetMessage(message, messageSize, "Unsupported or invalid BCSTM");
            return false;
        }
        if (!Configure())
        {
            Release();
            SetMessage(message, messageSize, "Audio setup failed or memory full");
            return false;
        }
        currentBlock = 0;
        for (unsigned b = 0; b < BUFFER_COUNT && currentBlock < streamInfo.blockCount; ++b)
        {
            if (!FillBuffer(b))
            {
                Release();
                SetMessage(message, messageSize, "Could not stream BCSTM data");
                return false;
            }
        }
        playing = true;
        SetMessage(message, messageSize, streamInfo.looping
            ? "Playing BCSTM theme music" : "Playing BCSTM");
        return true;
    }

    void Update()
    {
        if (!playing || paused)
            return;
        if (draining)
        {
            if (AllBuffersDone())
                Release();
            return;
        }

        bool allDone = true;
        for (unsigned ch = 0; ch < streamInfo.channels; ++ch)
            if (waveBuffers[ch][bufferCursor].status != NDSP_WBUF_DONE)
                allDone = false;
        if (!allDone)
            return;

        if (!streamInfo.looping && currentBlock >= streamInfo.blockCount)
        {
            draining = true;
            return;
        }
        if (!FillBuffer(bufferCursor))
        {
            Release();
            return;
        }
        bufferCursor = (bufferCursor + 1) % BUFFER_COUNT;
    }

    void SetPaused(bool value)
    {
        if (!playing || paused == value)
            return;
        paused = value;
        for (unsigned ch = 0; ch < streamInfo.channels; ++ch)
            ndspChnSetPaused(ch, paused);
    }

    void Stop()
    {
        if (playing || streamFile || backendReady)
            Release();
    }

    bool IsPlaying()
    {
        return playing;
    }
}
