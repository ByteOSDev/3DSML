#pragma once

namespace M4AAdapter
{
    // Demux an AAC-LC M4A/MP4 audio track into a temporary ADTS stream.
    // The source file is never modified.
    bool ConvertToAdts(const char* inputPath, const char* outputPath,
        char* error, unsigned errorSize);
}
