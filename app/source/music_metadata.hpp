#pragma once

namespace MusicMetadata
{
    struct Track
    {
        char title[96];
        char artist[64];
        char album[80];
        char albumArtist[64];
        char genre[40];
        char year[12];
        char track[12];
        char disc[12];
        char composer[64];
        char comment[80];
        char codec[16];
        char technical[32];
        char duration[16];
        char coverPath[224];
    };

    void Read(const char* path, const char* fallbackTitle, Track* output);
    bool ExtractCover(const char* path, const char* outputPath);
}
