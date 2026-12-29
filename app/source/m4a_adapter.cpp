#define MINIMP4_IMPLEMENTATION
#include "minimp4.h"
#include "m4a_adapter.hpp"

#include <cstdio>
#include <cstring>
#include <sys/stat.h>

namespace
{
    int ReadAt(int64_t offset, void* buffer, size_t size, void* token)
    {
        FILE* file = static_cast<FILE*>(token);
        if (!file || offset < 0 || std::fseek(file, static_cast<long>(offset), SEEK_SET) != 0)
            return 0;
        return std::fread(buffer, 1, size, file) == size;
    }

    void Error(char* output, unsigned size, const char* message)
    {
        if (output && size) std::snprintf(output, size, "%s", message);
    }

    unsigned ReadAudioConfig(const unsigned char* data, unsigned size,
        unsigned* profile, unsigned* frequency, unsigned* channels)
    {
        if (!data || size < 2) return 0;
        unsigned objectType = data[0] >> 3;
        unsigned frequencyIndex = ((data[0] & 7u) << 1) | (data[1] >> 7);
        unsigned channelConfig = (data[1] >> 3) & 15u;
        if (objectType == 31 || frequencyIndex >= 13 || channelConfig == 0 ||
            channelConfig > 7 || objectType != 2)
            return 0;
        *profile = objectType - 1;
        *frequency = frequencyIndex;
        *channels = channelConfig;
        return 1;
    }

    bool WriteAdtsHeader(FILE* output, unsigned payloadSize,
        unsigned profile, unsigned frequency, unsigned channels)
    {
        const unsigned frameSize = payloadSize + 7;
        if (frameSize > 0x1FFF) return false;
        unsigned char h[7] = {
            0xFF, 0xF1,
            static_cast<unsigned char>((profile << 6) | (frequency << 2) | (channels >> 2)),
            static_cast<unsigned char>(((channels & 3u) << 6) | (frameSize >> 11)),
            static_cast<unsigned char>((frameSize >> 3) & 0xFF),
            static_cast<unsigned char>(((frameSize & 7u) << 5) | 0x1F),
            0xFC
        };
        return std::fwrite(h, 1, sizeof(h), output) == sizeof(h);
    }
}

namespace M4AAdapter
{
    bool ReadMetadata(const char* inputPath, Metadata* metadata)
    {
        if (!inputPath || !metadata) return false;
        std::memset(metadata, 0, sizeof(*metadata));
        FILE* input = std::fopen(inputPath, "rb");
        if (!input) return false;
        if (std::fseek(input, 0, SEEK_END) != 0)
        {
            std::fclose(input);
            return false;
        }
        const long size = std::ftell(input);
        MP4D_demux_t mp4 = {};
        const bool opened = size > 0 && MP4D_open(&mp4, ReadAt, input, size);
        if (opened)
        {
            const auto copy = [](char* out, size_t cap, const unsigned char* value)
            {
                if (value) std::snprintf(out, cap, "%s", reinterpret_cast<const char*>(value));
            };
            copy(metadata->title, sizeof(metadata->title), mp4.tag.title);
            copy(metadata->artist, sizeof(metadata->artist), mp4.tag.artist);
            copy(metadata->album, sizeof(metadata->album), mp4.tag.album);
            copy(metadata->year, sizeof(metadata->year), mp4.tag.year);
            copy(metadata->comment, sizeof(metadata->comment), mp4.tag.comment);
            copy(metadata->genre, sizeof(metadata->genre), mp4.tag.genre);
            for (unsigned i = 0; i < mp4.track_count; ++i)
            {
                const MP4D_track_t& track = mp4.track[i];
                if (track.handler_type == MP4D_HANDLER_TYPE_SOUN)
                {
                    std::snprintf(metadata->codec, sizeof(metadata->codec), "AAC");
                    std::snprintf(metadata->technical, sizeof(metadata->technical),
                        "%u Hz / %u ch", track.SampleDescription.audio.samplerate_hz,
                        track.SampleDescription.audio.channelcount);
                    if (track.timescale)
                    {
                        const unsigned long long duration =
                            (static_cast<unsigned long long>(track.duration_hi) << 32) |
                            track.duration_lo;
                        const unsigned seconds = static_cast<unsigned>(
                            duration / track.timescale);
                        std::snprintf(metadata->duration, sizeof(metadata->duration),
                            "%u:%02u", seconds / 60, seconds % 60);
                    }
                    break;
                }
            }
            MP4D_close(&mp4);
        }
        std::fclose(input);
        return opened;
    }

    bool ConvertToAdts(const char* inputPath, const char* outputPath,
        char* error, unsigned errorSize)
    {
        if (!inputPath || !outputPath)
        {
            Error(error, errorSize, "Invalid M4A path");
            return false;
        }
        FILE* input = std::fopen(inputPath, "rb");
        if (!input)
        {
            Error(error, errorSize, "Could not open M4A file");
            return false;
        }
        if (std::fseek(input, 0, SEEK_END) != 0)
        {
            std::fclose(input);
            Error(error, errorSize, "Could not inspect M4A file");
            return false;
        }
        const long fileSize = std::ftell(input);
        if (fileSize <= 0 || std::fseek(input, 0, SEEK_SET) != 0)
        {
            std::fclose(input);
            Error(error, errorSize, "M4A file is empty or too large");
            return false;
        }

        MP4D_demux_t mp4 = {};
        if (!MP4D_open(&mp4, ReadAt, input, fileSize))
        {
            std::fclose(input);
            Error(error, errorSize, "Could not parse M4A container");
            return false;
        }

        int audioTrack = -1;
        for (unsigned i = 0; i < mp4.track_count; ++i)
        {
            const MP4D_track_t& track = mp4.track[i];
            if (track.handler_type == MP4D_HANDLER_TYPE_SOUN &&
                track.sample_entry == FOUR_CHAR_INT('m','p','4','a') &&
                track.object_type_indication == MP4_OBJECT_TYPE_AUDIO_ISO_IEC_14496_3 &&
                track.dsi && track.dsi_bytes >= 2 && track.sample_count > 0)
            {
                audioTrack = static_cast<int>(i);
                break;
            }
        }
        if (audioTrack < 0)
        {
            MP4D_close(&mp4);
            std::fclose(input);
            Error(error, errorSize, "M4A needs an AAC audio track");
            return false;
        }

        const MP4D_track_t& track = mp4.track[audioTrack];
        unsigned profile = 0, frequency = 0, channels = 0;
        if (!ReadAudioConfig(track.dsi, track.dsi_bytes, &profile, &frequency, &channels))
        {
            MP4D_close(&mp4);
            std::fclose(input);
            Error(error, errorSize, "Unsupported M4A AAC profile or layout");
            return false;
        }

        FILE* output = std::fopen(outputPath, "wb");
        if (!output)
        {
            MP4D_close(&mp4);
            std::fclose(input);
            Error(error, errorSize, "Could not create temporary AAC stream");
            return false;
        }

        unsigned char sample[8192];
        bool success = track.sample_count <= 500000;
        for (unsigned i = 0; success && i < track.sample_count; ++i)
        {
            unsigned bytes = 0, dts = 0, pts = 0, duration = 0;
            int sync = 0;
            const MP4D_file_offset_t offset = MP4D_frame_offset(&mp4,
                static_cast<unsigned>(audioTrack), i, &bytes, &dts, &pts, &duration, &sync);
            (void)dts; (void)pts; (void)duration; (void)sync;
            if (!bytes || bytes > sizeof(sample) ||
                offset > static_cast<MP4D_file_offset_t>(fileSize) ||
                bytes > static_cast<unsigned long long>(fileSize) - offset ||
                !ReadAt(static_cast<int64_t>(offset), sample, bytes, input) ||
                !WriteAdtsHeader(output, bytes, profile, frequency, channels) ||
                std::fwrite(sample, 1, bytes, output) != bytes)
                success = false;
        }

        if (std::fclose(output) != 0) success = false;
        MP4D_close(&mp4);
        std::fclose(input);
        if (!success)
        {
            std::remove(outputPath);
            Error(error, errorSize, "M4A AAC conversion failed or exceeded limits");
            return false;
        }
        return true;
    }
}
