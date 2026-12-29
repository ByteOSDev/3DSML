#include "theme_assets.hpp"
#include "miniz/miniz.h"
#include "miniz/miniz_tinfl.h"
#include "miniz/miniz_zip.h"

#include <ctime>

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <sys/stat.h>
#include <unistd.h>
#include <jpeglib.h>
#include <setjmp.h>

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

    void RemoveThemeStagingFiles(const char* directory)
    {
        if (!directory || !*directory)
            return;
        const char* names[] = {
            ".incomplete", "body_LZ.bin", "music.bcstm", "preview.png",
            "background_top.png", "background_bottom.png", "theme.ini",
            "background_top.rgb565", "background_bottom.rgb565", "preview.rgb565"
        };
        for (const char* name : names)
        {
            char path[320] = {};
            std::snprintf(path, sizeof(path), "%s/%s", directory, name);
            std::remove(path);
        }
        rmdir(directory);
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

namespace
{
    struct JpegFailure
    {
        jpeg_error_mgr base;
        jmp_buf jump;
    };

    void JpegFail(j_common_ptr common)
    {
        JpegFailure* error = reinterpret_cast<JpegFailure*>(common->err);
        longjmp(error->jump, 1);
    }
}

namespace ThemeAssets
{
    bool ConvertImageToRgb565(const char* imagePath, const char* outputPath,
        unsigned targetWidth, unsigned targetHeight, bool contain,
        char* error, unsigned errorSize)
    {
        if (!imagePath || !outputPath || !targetWidth || !targetHeight ||
            targetWidth > 512 || targetHeight > 256)
        {
            SetError(error, errorSize, "Invalid image conversion dimensions");
            return false;
        }
        FILE* input = std::fopen(imagePath, "rb");
        if (!input)
        {
            SetError(error, errorSize, "Could not open cover image");
            return false;
        }
        unsigned char signature[8] = {};
        const size_t got = std::fread(signature, 1, sizeof(signature), input);
        std::rewind(input);
        static const unsigned char png[8] = {137,80,78,71,13,10,26,10};
        if (got == sizeof(png) && std::memcmp(signature, png, sizeof(png)) == 0)
        {
            std::fclose(input);
            return ConvertPngToRgb565(imagePath, outputPath, targetWidth,
                targetHeight, contain, error, errorSize);
        }

        jpeg_decompress_struct decoder = {};
        JpegFailure failure = {};
        decoder.err = jpeg_std_error(&failure.base);
        failure.base.error_exit = JpegFail;
        if (setjmp(failure.jump))
        {
            jpeg_destroy_decompress(&decoder);
            std::fclose(input);
            std::remove(outputPath);
            SetError(error, errorSize, "JPEG cover could not be decoded");
            return false;
        }
        jpeg_create_decompress(&decoder);
        jpeg_stdio_src(&decoder, input);
        jpeg_save_markers(&decoder, JPEG_APP0 + 1, 0xFFFF);
        if (jpeg_read_header(&decoder, TRUE) != JPEG_HEADER_OK)
        {
            jpeg_destroy_decompress(&decoder);
            std::fclose(input);
            SetError(error, errorSize, "Invalid JPEG cover");
            return false;
        }
        unsigned orientation = 1;
        for (jpeg_saved_marker_ptr marker = decoder.marker_list; marker; marker = marker->next)
        {
            if (marker->marker != JPEG_APP0 + 1 || marker->data_length < 14 ||
                std::memcmp(marker->data, "Exif\0\0", 6) != 0) continue;
            const unsigned char* exif = marker->data + 6;
            const bool little = exif[0] == 'I' && exif[1] == 'I';
            if (!little && !(exif[0] == 'M' && exif[1] == 'M')) continue;
            auto read16 = [&](unsigned offset) -> unsigned {
                if (offset + 2 > marker->data_length - 6) return 0;
                return little ? (exif[offset] | (exif[offset + 1] << 8)) :
                    ((exif[offset] << 8) | exif[offset + 1]);
            };
            auto read32 = [&](unsigned offset) -> unsigned {
                if (offset + 4 > marker->data_length - 6) return 0;
                return little ? (exif[offset] | (exif[offset + 1] << 8) |
                    (exif[offset + 2] << 16) | (exif[offset + 3] << 24)) :
                    ((exif[offset] << 24) | (exif[offset + 1] << 16) |
                    (exif[offset + 2] << 8) | exif[offset + 3]);
            };
            if (read16(2) != 42) continue;
            const unsigned exifLength = marker->data_length - 6;
            const unsigned ifd = read32(4);
            if (ifd > exifLength || exifLength - ifd < 2) continue;
            const unsigned count = read16(ifd);
            if (count > (exifLength - ifd - 2) / 12) continue;
            for (unsigned n = 0; n < count; ++n)
            {
                const unsigned entry = ifd + 2 + n * 12;
                if (read16(entry) == 0x0112 && read16(entry + 2) == 3 &&
                    read32(entry + 4) >= 1)
                {
                    orientation = read16(entry + 8);
                    break;
                }
            }
            break;
        }
        // Let libjpeg perform its scaled IDCT for large covers before the
        // final square fit; this avoids expensive full-resolution sampling.
        const unsigned largestSource = decoder.image_width > decoder.image_height ?
            decoder.image_width : decoder.image_height;
        decoder.scale_num = 1;
        decoder.scale_denom = largestSource > targetWidth * 8 ? 8 :
            largestSource > targetWidth * 4 ? 4 :
            largestSource > targetWidth * 2 ? 2 : 1;
        decoder.out_color_space = JCS_RGB;
        jpeg_start_decompress(&decoder);
        const unsigned sourceWidth = decoder.output_width;
        const unsigned sourceHeight = decoder.output_height;
        if (!sourceWidth || !sourceHeight || sourceWidth > 4096 || sourceHeight > 4096 ||
            decoder.output_components != 3)
        {
            jpeg_destroy_decompress(&decoder);
            std::fclose(input);
            SetError(error, errorSize, "JPEG dimensions are unsupported");
            return false;
        }
        const bool rotate = orientation >= 5 && orientation <= 8;
        const unsigned orientedWidth = rotate ? sourceHeight : sourceWidth;
        const unsigned orientedHeight = rotate ? sourceWidth : sourceHeight;
        unsigned drawWidth = targetWidth, drawHeight = targetHeight;
        if (contain)
        {
            const float scaleX = static_cast<float>(targetWidth) / orientedWidth;
            const float scaleY = static_cast<float>(targetHeight) / orientedHeight;
            const float scale = scaleX < scaleY ? scaleX : scaleY;
            drawWidth = static_cast<unsigned>(orientedWidth * scale);
            drawHeight = static_cast<unsigned>(orientedHeight * scale);
            if (!drawWidth) drawWidth = 1;
            if (!drawHeight) drawHeight = 1;
        }
        const unsigned left = (targetWidth - drawWidth) / 2;
        const unsigned top = (targetHeight - drawHeight) / 2;
        unsigned char* scanline = static_cast<unsigned char*>(
            std::malloc(static_cast<size_t>(sourceWidth) * 3));
        unsigned short* canvas = static_cast<unsigned short*>(
            std::malloc(static_cast<size_t>(targetWidth) * targetHeight * sizeof(unsigned short)));
        if (!scanline || !canvas)
        {
            if (scanline) std::free(scanline);
            if (canvas) std::free(canvas);
            jpeg_destroy_decompress(&decoder);
            std::fclose(input);
            SetError(error, errorSize, "Not enough memory for JPEG cover");
            return false;
        }
        const unsigned short background = static_cast<unsigned short>((28u >> 3) << 11 |
            (32u >> 2) << 5 | (42u >> 3));
        for (unsigned i = 0; i < targetWidth * targetHeight; ++i) canvas[i] = background;
        bool success = true;
        while (decoder.output_scanline < decoder.output_height && success)
        {
            const unsigned sy = decoder.output_scanline;
            JSAMPROW ptr = scanline;
            if (jpeg_read_scanlines(&decoder, &ptr, 1) != 1) { success = false; break; }
            for (unsigned sx = 0; sx < sourceWidth; ++sx)
            {
                unsigned ox = sx, oy = sy;
                switch (orientation)
                {
                    case 2: ox = sourceWidth - 1 - sx; break;
                    case 3: ox = sourceWidth - 1 - sx; oy = sourceHeight - 1 - sy; break;
                    case 4: oy = sourceHeight - 1 - sy; break;
                    case 5: ox = sy; oy = sx; break;
                    case 6: ox = sourceHeight - 1 - sy; oy = sx; break;
                    case 7: ox = sourceHeight - 1 - sy; oy = sourceWidth - 1 - sx; break;
                    case 8: ox = sy; oy = sourceWidth - 1 - sx; break;
                    default: break;
                }
                const unsigned dx = left + static_cast<unsigned>(
                    (static_cast<unsigned long long>(ox) * drawWidth) / orientedWidth);
                const unsigned dy = top + static_cast<unsigned>(
                    (static_cast<unsigned long long>(oy) * drawHeight) / orientedHeight);
                if (dx >= targetWidth || dy >= targetHeight) continue;
                const unsigned char* rgb = scanline + sx * 3;
                canvas[dy * targetWidth + dx] = static_cast<unsigned short>(
                    ((rgb[0] >> 3) << 11) | ((rgb[1] >> 2) << 5) | (rgb[2] >> 3));
            }
        }
        jpeg_finish_decompress(&decoder);
        FILE* output = success ? std::fopen(outputPath, "wb") : nullptr;
        if (!output) success = false;
        if (success)
        {
            unsigned char row[512 * 2] = {};
            for (unsigned y = 0; y < targetHeight && success; ++y)
            {
                for (unsigned x = 0; x < targetWidth; ++x)
                {
                    const unsigned short pixel = canvas[y * targetWidth + x];
                    row[x * 2] = static_cast<unsigned char>(pixel & 255);
                    row[x * 2 + 1] = static_cast<unsigned char>(pixel >> 8);
                }
                success = std::fwrite(row, 2, targetWidth, output) == targetWidth;
            }
            if (std::fclose(output) != 0) success = false;
        }
        jpeg_destroy_decompress(&decoder);
        std::free(scanline);
        std::free(canvas);
        std::fclose(input);
        if (!success)
        {
            std::remove(outputPath);
            SetError(error, errorSize, "Could not convert JPEG cover");
        }
        return success;
    }

    bool ConvertPngToRgb565(const char* pngPath, const char* outputPath,
        unsigned targetWidth, unsigned targetHeight, bool contain,
        char* error, unsigned errorSize)
    {
        if (!pngPath || !outputPath || !targetWidth || !targetHeight ||
            targetWidth > 512 || targetHeight > 256)
        {
            SetError(error, errorSize, "Invalid PNG conversion dimensions");
            return false;
        }
        FILE* file = std::fopen(pngPath, "rb");
        if (!file)
        {
            SetError(error, errorSize, "Could not open PNG");
            return false;
        }
        std::fseek(file, 0, SEEK_END);
        const long fileLength = std::ftell(file);
        std::rewind(file);
        if (fileLength < 57 || fileLength > 2 * 1024 * 1024)
        {
            std::fclose(file);
            SetError(error, errorSize, "PNG size is outside the supported limit");
            return false;
        }
        unsigned char* fileData = static_cast<unsigned char*>(std::malloc(fileLength));
        if (!fileData || std::fread(fileData, 1, fileLength, file) !=
            static_cast<size_t>(fileLength))
        {
            if (fileData) std::free(fileData);
            std::fclose(file);
            SetError(error, errorSize, "Could not read PNG");
            return false;
        }
        std::fclose(file);

        static const unsigned char signature[8] =
            {137, 80, 78, 71, 13, 10, 26, 10};
        bool valid = std::memcmp(fileData, signature, sizeof(signature)) == 0;
        unsigned width = 0, height = 0, channels = 0, colorType = 0;
        unsigned char palette[768] = {};
        unsigned char paletteAlpha[256];
        std::memset(paletteAlpha, 255, sizeof(paletteAlpha));
        unsigned paletteEntries = 0;
        unsigned char* compressed = static_cast<unsigned char*>(
            std::malloc(2 * 1024 * 1024));
        unsigned compressedSize = 0;
        bool sawHeader = false, sawEnd = false, sawPalette = false;
        bool sawTransparency = false, sawIdat = false, idatEnded = false;
        unsigned cursor = 8;
        while (valid && cursor + 12 <= static_cast<unsigned>(fileLength))
        {
            const unsigned chunkSize = (static_cast<unsigned>(fileData[cursor]) << 24) |
                (static_cast<unsigned>(fileData[cursor + 1]) << 16) |
                (static_cast<unsigned>(fileData[cursor + 2]) << 8) |
                static_cast<unsigned>(fileData[cursor + 3]);
            if (chunkSize > static_cast<unsigned>(fileLength) - cursor - 12)
            {
                valid = false;
                break;
            }
            const unsigned char* type = fileData + cursor + 4;
            const unsigned char* data = fileData + cursor + 8;
            const unsigned expectedCrc = (static_cast<unsigned>(
                fileData[cursor + 8 + chunkSize]) << 24) |
                (static_cast<unsigned>(fileData[cursor + 9 + chunkSize]) << 16) |
                (static_cast<unsigned>(fileData[cursor + 10 + chunkSize]) << 8) |
                static_cast<unsigned>(fileData[cursor + 11 + chunkSize]);
            const unsigned actualCrc = static_cast<unsigned>(
                mz_crc32(0, type, chunkSize + 4));
            if (actualCrc != expectedCrc)
            {
                valid = false;
                break;
            }
            if (std::memcmp(type, "IHDR", 4) == 0)
            {
                if (sawHeader || cursor != 8 || chunkSize != 13)
                {
                    valid = false;
                    break;
                }
                width = (static_cast<unsigned>(data[0]) << 24) |
                    (static_cast<unsigned>(data[1]) << 16) |
                    (static_cast<unsigned>(data[2]) << 8) | data[3];
                height = (static_cast<unsigned>(data[4]) << 24) |
                    (static_cast<unsigned>(data[5]) << 16) |
                    (static_cast<unsigned>(data[6]) << 8) | data[7];
                if (!width || !height || width > 512 || height > 256 ||
                    data[8] != 8 || (data[9] != 0 && data[9] != 2 &&
                        data[9] != 3 && data[9] != 4 && data[9] != 6) ||
                    data[10] != 0 || data[11] != 0 || data[12] != 0)
                    valid = false;
                colorType = data[9];
                channels = colorType == 6 ? 4 : colorType == 4 ? 2 :
                    colorType == 2 ? 3 : 1;
                sawHeader = true;
            }
            else if (std::memcmp(type, "PLTE", 4) == 0)
            {
                if (!sawHeader || sawPalette || sawIdat || chunkSize == 0 || chunkSize > sizeof(palette) ||
                    chunkSize % 3 != 0)
                {
                    valid = false;
                    break;
                }
                std::memcpy(palette, data, chunkSize);
                paletteEntries = chunkSize / 3;
                sawPalette = true;
            }
            else if (std::memcmp(type, "tRNS", 4) == 0 && colorType == 3)
            {
                if (!sawPalette || sawTransparency || sawIdat || chunkSize > sizeof(paletteAlpha))
                {
                    valid = false;
                    break;
                }
                std::memcpy(paletteAlpha, data, chunkSize);
                sawTransparency = true;
            }
            else if (std::memcmp(type, "IDAT", 4) == 0)
            {
                if (!sawHeader || idatEnded || (colorType == 3 && !sawPalette) || !compressed ||
                    chunkSize > 2 * 1024 * 1024 - compressedSize)
                {
                    valid = false;
                    break;
                }
                std::memcpy(compressed + compressedSize, data, chunkSize);
                compressedSize += chunkSize;
                sawIdat = true;
            }
            else if (std::memcmp(type, "IEND", 4) == 0)
            {
                if (chunkSize != 0 || !sawIdat) valid = false;
                sawEnd = true;
                cursor += chunkSize + 12;
                break;
            }
            else
            {
                if (sawIdat) idatEnded = true;
                if ((type[0] & 0x20) == 0)
                    valid = false;
            }
            if (sawIdat && std::memcmp(type, "IDAT", 4) != 0)
                idatEnded = true;
            cursor += chunkSize + 12;
        }

        const unsigned rowBytes = width * channels;
        const size_t decodedSize = static_cast<size_t>(rowBytes + 1) * height;
        unsigned char* decoded = nullptr;
        if (valid && sawHeader && sawEnd && compressedSize && decodedSize <= 600000 &&
            (colorType != 3 || paletteEntries > 0))
            decoded = static_cast<unsigned char*>(std::malloc(decodedSize));
        if (!decoded) valid = false;
        if (valid)
        {
            mz_ulong outputSize = static_cast<mz_ulong>(decodedSize);
            if (mz_uncompress(decoded, &outputSize, compressed, compressedSize) != MZ_OK ||
                outputSize != decodedSize)
                valid = false;
        }
        if (compressed) std::free(compressed);
        std::free(fileData);

        if (valid)
        {
            for (unsigned y = 0; y < height; ++y)
            {
                unsigned char* row = decoded + static_cast<size_t>(y) * (rowBytes + 1);
                const unsigned filter = row[0];
                unsigned char* pixels = row + 1;
                const unsigned char* previous = y ? decoded +
                    static_cast<size_t>(y - 1) * (rowBytes + 1) + 1 : nullptr;
                if (filter > 4) { valid = false; break; }
                for (unsigned x = 0; x < rowBytes; ++x)
                {
                    const int left = x >= channels ? pixels[x - channels] : 0;
                    const int above = previous ? previous[x] : 0;
                    const int upperLeft = previous && x >= channels ?
                        previous[x - channels] : 0;
                    int predictor = 0;
                    if (filter == 1) predictor = left;
                    else if (filter == 2) predictor = above;
                    else if (filter == 3) predictor = (left + above) / 2;
                    else if (filter == 4)
                    {
                        const int p = left + above - upperLeft;
                        const int pa = std::abs(p - left);
                        const int pb = std::abs(p - above);
                        const int pc = std::abs(p - upperLeft);
                        predictor = pa <= pb && pa <= pc ? left :
                            (pb <= pc ? above : upperLeft);
                    }
                    pixels[x] = static_cast<unsigned char>(pixels[x] + predictor);
                }
            }
        }

        FILE* output = nullptr;
        if (valid)
            output = std::fopen(outputPath, "wb");
        if (!output) valid = false;
        if (valid)
        {
            unsigned drawWidth = targetWidth;
            unsigned drawHeight = targetHeight;
            unsigned destX = 0, destY = 0;
            if (contain)
            {
                const unsigned long long scaleX = (static_cast<unsigned long long>(targetWidth) << 16) / width;
                const unsigned long long scaleY = (static_cast<unsigned long long>(targetHeight) << 16) / height;
                const unsigned long long scale = scaleX < scaleY ? scaleX : scaleY;
                drawWidth = static_cast<unsigned>((static_cast<unsigned long long>(width) * scale) >> 16);
                drawHeight = static_cast<unsigned>((static_cast<unsigned long long>(height) * scale) >> 16);
                if (!drawWidth) drawWidth = 1;
                if (!drawHeight) drawHeight = 1;
                destX = (targetWidth - drawWidth) / 2;
                destY = (targetHeight - drawHeight) / 2;
            }
            unsigned char row[512 * 2] = {};
            bool writeOk = true;
            for (unsigned y = 0; y < targetHeight && writeOk; ++y)
            {
                for (unsigned x = 0; x < targetWidth; ++x)
                {
                    unsigned red = 28, green = 32, blue = 42;
                    if (x >= destX && x < destX + drawWidth &&
                        y >= destY && y < destY + drawHeight)
                    {
                        const unsigned sx = static_cast<unsigned>(
                            (static_cast<unsigned long long>(x - destX) * width) / drawWidth);
                        const unsigned sy = static_cast<unsigned>(
                            (static_cast<unsigned long long>(y - destY) * height) / drawHeight);
                        const unsigned char* pixel = decoded +
                            static_cast<size_t>(sy) * (rowBytes + 1) + 1 + sx * channels;
                        unsigned alpha = 255;
                        if (colorType == 0)
                            red = green = blue = pixel[0];
                        else if (colorType == 2)
                        {
                            red = pixel[0]; green = pixel[1]; blue = pixel[2];
                        }
                        else if (colorType == 3)
                        {
                            const unsigned index = pixel[0];
                            if (index >= paletteEntries)
                            {
                                valid = false;
                                break;
                            }
                            red = palette[index * 3];
                            green = palette[index * 3 + 1];
                            blue = palette[index * 3 + 2];
                            alpha = paletteAlpha[index];
                        }
                        else if (colorType == 4)
                        {
                            red = green = blue = pixel[0];
                            alpha = pixel[1];
                        }
                        else
                        {
                            red = pixel[0]; green = pixel[1]; blue = pixel[2];
                            alpha = pixel[3];
                        }
                        if (alpha != 255)
                        {
                            red = (red * alpha + 28 * (255 - alpha)) / 255;
                            green = (green * alpha + 32 * (255 - alpha)) / 255;
                            blue = (blue * alpha + 42 * (255 - alpha)) / 255;
                        }
                    }
                    const unsigned short color = static_cast<unsigned short>(((red >> 3) << 11) |
                        ((green >> 2) << 5) | (blue >> 3));
                    row[x * 2] = static_cast<unsigned char>(color & 0xFF);
                    row[x * 2 + 1] = static_cast<unsigned char>(color >> 8);
                }
                writeOk = std::fwrite(row, 2, targetWidth, output) == targetWidth;
            }
            if (std::fclose(output) != 0) writeOk = false;
            if (!writeOk) valid = false;
        }
        if (decoded) std::free(decoded);
        if (!valid)
        {
            if (output) std::remove(outputPath);
            SetError(error, errorSize, "Unsupported, malformed, or oversized PNG");
            return false;
        }
        if (error && errorSize) error[0] = 0;
        return true;
    }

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

    bool ImportAnemoneZip(const char* zipPath, const char* outputDirectory,
        const char* themeName, const char* sourceUrl, char* error, unsigned errorSize)
    {
        if (!zipPath || !outputDirectory || !themeName || !*zipPath ||
            !*outputDirectory || !*themeName)
        {
            SetError(error, errorSize, "Invalid theme import arguments");
            return false;
        }

        struct stat archiveInfo = {};
        if (stat(zipPath, &archiveInfo) != 0 || archiveInfo.st_size < 22 ||
            archiveInfo.st_size > 16 * 1024 * 1024)
        {
            SetError(error, errorSize, "Theme ZIP is missing or exceeds 16 MB");
            return false;
        }

        struct stat existingDirectory = {};
        if (stat(outputDirectory, &existingDirectory) == 0 ||
            mkdir(outputDirectory, 0777) != 0)
        {
            SetError(error, errorSize, "Theme staging folder already exists or cannot be created");
            return false;
        }
        char sentinelPath[256] = {};
        std::snprintf(sentinelPath, sizeof(sentinelPath), "%s/.incomplete", outputDirectory);
        FILE* sentinel = std::fopen(sentinelPath, "wb");
        if (!sentinel)
        {
            RemoveThemeStagingFiles(outputDirectory);
            SetError(error, errorSize, "Could not create theme staging folder");
            return false;
        }
        std::fclose(sentinel);

        mz_zip_archive archive = {};
        if (!mz_zip_reader_init_file(&archive, zipPath, 0))
        {
            RemoveThemeStagingFiles(outputDirectory);
            SetError(error, errorSize, "Invalid or unsupported ZIP archive");
            return false;
        }

        unsigned totalBytes = 0;
        unsigned recognized = 0;
        unsigned seen = 0;
        bool success = true;
        if (archive.m_total_files > 64)
            success = false;

        for (mz_uint index = 0; index < archive.m_total_files && success; ++index)
        {
            mz_zip_archive_file_stat entry = {};
            if (!mz_zip_reader_file_stat(&archive, index, &entry))
            {
                success = false;
                break;
            }
            const unsigned unixMode = entry.m_external_attr >> 16;
            if ((unixMode & 0170000) == 0120000)
            {
                success = false;
                break;
            }
            if (entry.m_is_directory)
                continue;
            if (entry.m_is_encrypted || !entry.m_is_supported ||
                entry.m_uncomp_size > 8 * 1024 * 1024 ||
                entry.m_uncomp_size > 8 * 1024 * 1024 - totalBytes)
            {
                success = false;
                break;
            }
            totalBytes += static_cast<unsigned>(entry.m_uncomp_size);

            const char* name = entry.m_filename;
            if (!name || !*name || name[0] == '/' || name[0] == '\\' ||
                std::strchr(name, ':') || std::strstr(name, "..") ||
                std::strchr(name, '\\'))
            {
                success = false;
                break;
            }
            const char* baseName = std::strrchr(name, '/');
            if (baseName)
            {
                if (baseName == name || std::strchr(name, '/') != baseName)
                {
                    success = false;
                    break;
                }
                ++baseName;
            }
            else
                baseName = name;

            const char* allowed[] = {
                "body_LZ.bin", "BODY_LZ.BIN", "bgm.bcstm", "BGM.BCSTM",
                "preview.png", "background_top.png", "background_bottom.png",
                "theme.ini"
            };
            int asset = -1;
            for (int i = 0; i < 8; ++i)
                if (std::strcmp(baseName, allowed[i]) == 0)
                    asset = i;
            if (asset < 0)
                continue;
            // Case variants share the same canonical output filename.
            if (asset == 1) asset = 0;
            if (asset == 3) asset = 2;

            const unsigned bit = 1u << asset;
            if (seen & bit)
            {
                success = false;
                break;
            }
            seen |= bit;

            if ((asset <= 1 && entry.m_uncomp_size > 0x150000) ||
                ((asset == 4 || asset == 5 || asset == 6) &&
                 entry.m_uncomp_size > 2 * 1024 * 1024) ||
                (asset == 7 && entry.m_uncomp_size > 4096))
            {
                success = false;
                break;
            }

            char destination[256] = {};
            std::snprintf(destination, sizeof(destination), "%s/%s", outputDirectory,
                asset <= 1 ? "body_LZ.bin" :
                asset <= 3 ? "music.bcstm" :
                asset == 4 ? "preview.png" :
                asset == 5 ? "background_top.png" :
                asset == 6 ? "background_bottom.png" : "theme.ini");
            if (!mz_zip_reader_extract_to_file(&archive, index, destination, 0))
            {
                success = false;
                break;
            }

            if (asset <= 1)
            {
                FILE* body = std::fopen(destination, "rb");
                unsigned char magic = 0;
                if (!body || std::fread(&magic, 1, 1, body) != 1 || magic != 0x11)
                    success = false;
                if (body) std::fclose(body);
            }
            else if (asset == 2 || asset == 3)
            {
                FILE* music = std::fopen(destination, "rb");
                char magic[4] = {};
                if (!music || std::fread(magic, 1, 4, music) != 4 ||
                    std::memcmp(magic, "CSTM", 4) != 0)
                    success = false;
                if (music) std::fclose(music);
            }
            else if (asset >= 4 && asset <= 6)
            {
                FILE* image = std::fopen(destination, "rb");
                unsigned char signature[8] = {};
                static const unsigned char pngSignature[8] =
                    { 137, 80, 78, 71, 13, 10, 26, 10 };
                if (!image || std::fread(signature, 1, 8, image) != 8 ||
                    std::memcmp(signature, pngSignature, 8) != 0)
                    success = false;
                if (image) std::fclose(image);
            }
            if (success)
                ++recognized;
        }
        mz_zip_reader_end(&archive);

        if (success && recognized > 0 && (seen & 3u))
        {
            char bodyPath[256] = {};
            std::snprintf(bodyPath, sizeof(bodyPath), "%s/body_LZ.bin", outputDirectory);
            struct stat bodyInfo = {};
            if (stat(bodyPath, &bodyInfo) == 0)
            {
                ConvertedInfo converted = {};
                if (!ConvertBodyLZ(bodyPath, outputDirectory, &converted, error, errorSize))
                    success = false;
            }
        }
        else if (recognized == 0)
            success = false;

        if (success)
        {
            const struct PngAsset { const char* source; const char* output;
                unsigned width; unsigned height; bool contain; } pngAssets[] = {
                {"background_top.png", "background_top.rgb565", 400, 240, false},
                {"background_bottom.png", "background_bottom.rgb565", 320, 240, false},
                {"preview.png", "preview.rgb565", 400, 240, true}
            };
            for (const auto& asset : pngAssets)
            {
                char source[256] = {}, destination[256] = {};
                std::snprintf(source, sizeof(source), "%s/%s", outputDirectory, asset.source);
                std::snprintf(destination, sizeof(destination), "%s/%s", outputDirectory, asset.output);
                struct stat imageInfo = {};
                if (stat(source, &imageInfo) == 0)
                {
                    if (!ConvertPngToRgb565(source, destination, asset.width,
                        asset.height, asset.contain, error, errorSize))
                    {
                        success = false;
                        break;
                    }
                }
            }
        }

        if (success)
        {
            char manifestPath[256] = {};
            std::snprintf(manifestPath, sizeof(manifestPath), "%s/theme.ini", outputDirectory);
            struct stat manifestInfo = {};
            if (stat(manifestPath, &manifestInfo) != 0)
            {
                FILE* manifest = std::fopen(manifestPath, "wb");
                if (!manifest)
                    success = false;
                else
                {
                    std::fprintf(manifest, "format=1\nname=%.48s\nauthor=Imported from Anemone\nsource=%.180s\n",
                        themeName, sourceUrl ? sourceUrl : "");
                    if (std::fclose(manifest) != 0)
                        success = false;
                }
            }
        }

        if (success)
        {
            std::remove(sentinelPath);
            if (error && errorSize) error[0] = '\0';
            return true;
        }
        RemoveThemeStagingFiles(outputDirectory);
        SetError(error, errorSize, "Theme ZIP contains unsupported, unsafe, or invalid assets");
        return false;
    }

}
