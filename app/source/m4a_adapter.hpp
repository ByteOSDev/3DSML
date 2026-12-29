#pragma once

namespace M4AAdapter
{
    struct Metadata
    {
        char title[64];
        char artist[48];
        char album[64];
        char year[8];
        char comment[64];
        char genre[32];
        char codec[12];
        char technical[32];
        char duration[16];
    };
    bool ReadMetadata(const char* inputPath, Metadata* metadata);
    // Demux an AAC-LC M4A/MP4 audio track into a temporary ADTS stream.
    // The source file is never modified.
    bool ConvertToAdts(const char* inputPath, const char* outputPath,
        char* error, unsigned errorSize);
}
