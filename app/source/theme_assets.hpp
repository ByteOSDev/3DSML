#pragma once

namespace ThemeAssets
{
    struct ConvertedInfo
    {
        bool hasTop;
        bool hasBottom;
        unsigned topWidth;
        unsigned bottomWidth;
    };

    // Decode a Nintendo LZ11 body_LZ.bin and export supported static
    // backgrounds as row-major RGB565 files in outputDirectory.
    bool ConvertBodyLZ(const char* bodyPath, const char* outputDirectory,
        ConvertedInfo* info, char* error, unsigned errorSize);
    bool ConvertPngToRgb565(const char* pngPath, const char* outputPath,
        unsigned targetWidth, unsigned targetHeight, bool contain,
        char* error, unsigned errorSize);
    bool ConvertImageToRgb565(const char* imagePath, const char* outputPath,
        unsigned targetWidth, unsigned targetHeight, bool contain,
        char* error, unsigned errorSize);
    bool ImportAnemoneZip(const char* zipPath, const char* outputDirectory,
        const char* themeName, const char* sourceUrl, char* error, unsigned errorSize);
}
