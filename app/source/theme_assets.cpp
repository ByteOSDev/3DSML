#include "theme_assets.hpp"

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <sys/stat.h>

namespace
{
    constexpr unsigned MAX_COMPRESSED = 0x150000;
    constexpr unsigned MAX_DECOMPRESSED = 8 * 1024 * 1024;

    unsigned Read32(const unsigned char* p)
    {
        return static_cast<unsigned>(p[0]) |
            (static_cast<unsigned>(p[1]) << 8) |
            (static_cast<unsigned>(p[2]) << 16) |
            (static_cast<unsigned>(p[3]) << 24);
    }

    void SetError(char* output, unsigned capacity, const char* message)
    {
        if (output && capacity)
            std::snprintf(output, capacity, "%s", message ? message : "Theme conversion failed");
    }

    bool DecompressLZ11(const unsigned char* input, unsigned inputSize,
        unsigned char* output, unsigned outputSize)
    {
        if (!input || !output || inputSize < 4 || input[0] != 0x11)
            return false;

        unsigned declaredSize = static_cast<unsigned>(input[1]) |
            (static_cast<unsigned>(input[2]) << 8) |
            (static_cast<unsigned>(input[3]) << 16);
        unsigned cursor = 4;
        if (declaredSize == 0)
        {
            if (inputSize < 8)
                return false;
            declaredSize = Read32(input + 4);
            cursor = 8;
        }
        if (declaredSize != outputSize || declaredSize == 0 ||
            declaredSize > MAX_DECOMPRESSED)
            return false;

        unsigned written = 0;
        while (written < outputSize)
        {
            if (cursor >= inputSize)
                return false;
            const unsigned flags = input[cursor++];
            for (int bit = 7; bit >= 0 && written < outputSize; --bit)
            {
                if ((flags & (1u << bit)) == 0)
                {
                    if (cursor >= inputSize)
                        return false;
                    output[written++] = input[cursor++];
                    continue;
                }

                if (cursor >= inputSize)
                    return false;
                const unsigned first = input[cursor++];
                const unsigned kind = first >> 4;
                unsigned length = 0;
                unsigned displacement = 0;
                if (kind == 0)
                {
                    if (cursor + 2 > inputSize)
                        return false;
                    const unsigned second = input[cursor++];
                    const unsigned third = input[cursor++];
                    length = (((first & 0x0Fu) << 4) | (second >> 4)) + 0x11u;
                    displacement = (((second & 0x0Fu) << 8) | third) + 1u;
                }
                else if (kind == 1)
                {
                    if (cursor + 3 > inputSize)
                        return false;
                    const unsigned second = input[cursor++];
                    const unsigned third = input[cursor++];
                    const unsigned fourth = input[cursor++];
                    length = (((first & 0x0Fu) << 12) |
                        (second << 4) | (third >> 4)) + 0x111u;
                    displacement = (((third & 0x0Fu) << 8) | fourth) + 1u;
                }
                else
                {
                    if (cursor >= inputSize)
                        return false;
                    const unsigned second = input[cursor++];
                    length = kind + 1u;
                    displacement = (((first & 0x0Fu) << 8) | second) + 1u;
                }

                if (displacement > written || length > outputSize - written)
                    return false;
                for (unsigned i = 0; i < length; ++i)
                {
                    output[written] = output[written - displacement];
                    ++written;
                }
            }
        }
        return true;
    }

    bool ExportTexture(const unsigned char* body, unsigned bodySize,
        unsigned offset, unsigned paddedWidth, unsigned visibleWidth,
        const char* path)
    {
        constexpr unsigned height = 256;
        if (!offset || paddedWidth < visibleWidth ||
            offset > bodySize || paddedWidth * height * 2u > bodySize - offset)
            return false;

        FILE* file = std::fopen(path, "wb");
        if (!file)
            return false;

        // HOME Menu textures are stored as 8x8 tiled RGB565. Convert to
        // row-major pixels so the rest of 3DSML does not depend on that layout.
        const unsigned char* tiled = body + offset;
        unsigned char row[1024 * 2];
        bool success = true;
        for (unsigned y = 0; y < 240 && success; ++y)
        {
            const unsigned tileY = y / 8;
            const unsigned inTileY = y % 8;
            for (unsigned x = 0; x < visibleWidth; ++x)
            {
                const unsigned tileX = x / 8;
                const unsigned inTileX = x % 8;
                const unsigned tileIndex = tileY * (paddedWidth / 8) + tileX;
                const unsigned pixelIndex = tileIndex * 64 + inTileY * 8 + inTileX;
                const unsigned sourceOffset = pixelIndex * 2;
                row[x * 2] = tiled[sourceOffset];
                row[x * 2 + 1] = tiled[sourceOffset + 1];
            }
            success = std::fwrite(row, 2, visibleWidth, file) == visibleWidth;
        }
        if (std::fclose(file) != 0)
            success = false;
        if (!success)
            std::remove(path);
        return success;
    }
}

namespace ThemeAssets
{
    bool ConvertBodyLZ(const char* bodyPath, const char* outputDirectory,
        ConvertedInfo* info, char* error, unsigned errorSize)
    {
        if (info)
            *info = {};
        if (!bodyPath || !outputDirectory || !*bodyPath || !*outputDirectory)
        {
            SetError(error, errorSize, "Invalid theme path");
            return false;
        }

        FILE* file = std::fopen(bodyPath, "rb");
        if (!file)
        {
            SetError(error, errorSize, "Could not open body_LZ.bin");
            return false;
        }
        std::fseek(file, 0, SEEK_END);
        const long fileLength = std::ftell(file);
        std::rewind(file);
        if (fileLength < 8 || fileLength > static_cast<long>(MAX_COMPRESSED))
        {
            std::fclose(file);
            SetError(error, errorSize, "body_LZ.bin size is outside the supported limit");
            return false;
        }

        const unsigned compressedSize = static_cast<unsigned>(fileLength);
        unsigned char* compressed = static_cast<unsigned char*>(std::malloc(compressedSize));
        if (!compressed)
        {
            std::fclose(file);
            SetError(error, errorSize, "Not enough memory for theme data");
            return false;
        }
        const bool readOk = std::fread(compressed, 1, compressedSize, file) == compressedSize;
        std::fclose(file);
        if (!readOk || compressed[0] != 0x11)
        {
            std::free(compressed);
            SetError(error, errorSize, "Unsupported body_LZ.bin compression");
            return false;
        }

        unsigned unpackedSize = static_cast<unsigned>(compressed[1]) |
            (static_cast<unsigned>(compressed[2]) << 8) |
            (static_cast<unsigned>(compressed[3]) << 16);
        if (unpackedSize == 0 && compressedSize >= 8)
            unpackedSize = Read32(compressed + 4);
        if (unpackedSize < 0xD0 || unpackedSize > MAX_DECOMPRESSED)
        {
            std::free(compressed);
            SetError(error, errorSize, "Invalid decompressed theme size");
            return false;
        }

        unsigned char* body = static_cast<unsigned char*>(std::malloc(unpackedSize));
        if (!body)
        {
            std::free(compressed);
            SetError(error, errorSize, "Not enough memory to decode theme");
            return false;
        }
        const bool decoded = DecompressLZ11(compressed, compressedSize, body, unpackedSize);
        std::free(compressed);
        if (!decoded || Read32(body) != 1)
        {
            std::free(body);
            SetError(error, errorSize, "Invalid LZ11 data or unsupported theme version");
            return false;
        }

        mkdir(outputDirectory, 0777);
        char topPath[256] = {};
        char bottomPath[256] = {};
        std::snprintf(topPath, sizeof(topPath), "%s/background_top.rgb565", outputDirectory);
        std::snprintf(bottomPath, sizeof(bottomPath), "%s/background_bottom.rgb565", outputDirectory);

        const unsigned topType = Read32(body + 0x0C);
        const unsigned topFrame = Read32(body + 0x10);
        const unsigned bottomType = Read32(body + 0x20);
        const unsigned bottomFrame = Read32(body + 0x24);
        bool topOk = false;
        bool bottomOk = false;
        unsigned topWidth = 0;
        unsigned bottomWidth = 0;

        if (topType == 3 && topFrame <= 3)
        {
            topWidth = (topFrame == 1) ? 412 : 1008;
            const unsigned paddedWidth = (topFrame == 1) ? 512 : 1024;
            topOk = ExportTexture(body, unpackedSize, Read32(body + 0x18),
                paddedWidth, topWidth, topPath);
        }
        if (bottomType == 3 && bottomFrame <= 4)
        {
            if (bottomFrame == 1)
                bottomWidth = 320;
            else if (bottomFrame == 2 || bottomFrame == 4)
                bottomWidth = 320; // First frame of the flipbook sequence.
            else
                bottomWidth = 1008;
            const unsigned paddedWidth = bottomWidth == 320 ? 512 : 1024;
            bottomOk = ExportTexture(body, unpackedSize, Read32(body + 0x28),
                paddedWidth, bottomWidth, bottomPath);
        }

        std::free(body);
        if (info)
        {
            info->hasTop = topOk;
            info->hasBottom = bottomOk;
            info->topWidth = topOk ? topWidth : 0;
            info->bottomWidth = bottomOk ? bottomWidth : 0;
        }
        if (!topOk && !bottomOk)
        {
            SetError(error, errorSize, "Theme has no supported static background textures");
            return false;
        }
        if (error && errorSize)
            error[0] = '\0';
        return true;
    }
}
