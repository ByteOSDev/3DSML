#include "theme_qr.hpp"
#include "quirc/quirc.h"

#include <3ds.h>
#include <3ds/services/cam.h>
#include <cstdio>
#include <cstring>
#include <cstdlib>

namespace
{
    constexpr int CAMERA_WIDTH = 320;
    constexpr int CAMERA_HEIGHT = 240;
    constexpr u32 CAMERA_BYTES = CAMERA_WIDTH * CAMERA_HEIGHT * 2;
    constexpr u64 CAMERA_TIMEOUT = 300000000ULL;

    void Error(char* output, unsigned size, const char* message)
    {
        if (output && size)
            std::snprintf(output, size, "%s", message ? message : "QR scan failed");
    }

    bool IsPrintableText(const char* value, unsigned length)
    {
        if (!value || length == 0 || length > 240)
            return false;
        for (unsigned i = 0; i < length; ++i)
        {
            const unsigned char ch = static_cast<unsigned char>(value[i]);
            if (ch < 0x20 || ch > 0x7E)
                return false;
        }
        return true;
    }

    bool IsHttpsUrl(const char* value, unsigned length)
    {
        if (!value || length < 9 || length > 240 ||
            std::strncmp(value, "https://", 8) != 0)
            return false;
        const char* host = value + 8;
        if (!*host || *host == '/' || *host == '.' || *host == '-')
            return false;
        bool hostChar = false;
        for (unsigned i = 8; i < length; ++i)
        {
            const unsigned char c = static_cast<unsigned char>(value[i]);
            if (c <= 0x20 || c >= 0x7f || c == '\\' || c == '<' || c == '>' ||
                c == '"' || c == '\'')
                return false;
            if (c == '/' || c == '?' || c == '#')
                break;
            if (c == '@')
                return false;
            hostChar = true;
        }
        return hostChar;
    }
}

namespace ThemeQR
{
    bool ScanText(char* output, unsigned outputSize, char* error, unsigned errorSize)
    {
        if (!output || outputSize < 16)
        {
            Error(error, errorSize, "Invalid QR output buffer");
            return false;
        }
        output[0] = '\0';

        if (R_FAILED(camInit()))
        {
            Error(error, errorSize, "Camera service unavailable");
            return false;
        }

        u8* frame = static_cast<u8*>(linearAlloc(CAMERA_BYTES));
        struct quirc* decoder = quirc_new();
        Handle receiveEvent = 0;
        bool capturing = false;
        bool success = false;

        if (!frame || !decoder || quirc_resize(decoder, CAMERA_WIDTH, CAMERA_HEIGHT) < 0)
        {
            Error(error, errorSize, "Not enough memory for QR scanning");
            goto cleanup;
        }

        if (R_FAILED(CAMU_SetSize(SELECT_OUT1, SIZE_QVGA, CONTEXT_A)) ||
            R_FAILED(CAMU_SetOutputFormat(SELECT_OUT1, OUTPUT_RGB_565, CONTEXT_A)) ||
            R_FAILED(CAMU_SetFrameRate(SELECT_OUT1, FRAME_RATE_15)) ||
            R_FAILED(CAMU_SetAutoExposure(SELECT_OUT1, true)) ||
            R_FAILED(CAMU_SetAutoWhiteBalance(SELECT_OUT1, true)) ||
            R_FAILED(CAMU_SetTrimming(PORT_CAM1, false)))
        {
            Error(error, errorSize, "Could not configure outer camera");
            goto cleanup;
        }

        {
            u32 maxBytes = 0;
            if (R_FAILED(CAMU_GetMaxBytes(&maxBytes, CAMERA_WIDTH, CAMERA_HEIGHT)) ||
                maxBytes < CAMERA_BYTES ||
                R_FAILED(CAMU_SetTransferBytes(PORT_CAM1, maxBytes,
                    CAMERA_WIDTH, CAMERA_HEIGHT)))
            {
                Error(error, errorSize, "Could not configure camera buffer");
                goto cleanup;
            }
        }

        CAMU_Activate(SELECT_OUT1);
        CAMU_ClearBuffer(PORT_CAM1);
        if (R_FAILED(CAMU_StartCapture(PORT_CAM1)))
        {
            Error(error, errorSize, "Could not start camera");
            CAMU_Activate(SELECT_NONE);
            goto cleanup;
        }
        capturing = true;

        if (R_FAILED(CAMU_SetReceiving(&receiveEvent, frame, PORT_CAM1,
            CAMERA_BYTES, static_cast<s16>(CAMERA_BYTES))) ||
            R_FAILED(svcWaitSynchronization(receiveEvent, CAMERA_TIMEOUT)))
        {
            Error(error, errorSize, "Camera capture timed out");
            goto cleanup;
        }

        {
            int width = 0;
            int height = 0;
            u8* grayscale = quirc_begin(decoder, &width, &height);
            if (!grayscale || width != CAMERA_WIDTH || height != CAMERA_HEIGHT)
            {
                Error(error, errorSize, "QR decoder buffer unavailable");
                goto cleanup;
            }

            for (int y = 0; y < CAMERA_HEIGHT; ++y)
            {
                for (int x = 0; x < CAMERA_WIDTH; ++x)
                {
                    const unsigned offset = (y * CAMERA_WIDTH + x) * 2;
                    const u16 pixel = static_cast<u16>(frame[offset]) |
                        (static_cast<u16>(frame[offset + 1]) << 8);
                    const unsigned red = (pixel >> 11) & 31;
                    const unsigned green = (pixel >> 5) & 63;
                    const unsigned blue = pixel & 31;
                    const unsigned r8 = (red * 255) / 31;
                    const unsigned g8 = (green * 255) / 63;
                    const unsigned b8 = (blue * 255) / 31;
                    grayscale[y * CAMERA_WIDTH + x] =
                        static_cast<u8>((77 * r8 + 150 * g8 + 29 * b8) >> 8);
                }
            }
            quirc_end(decoder);
        }

        if (quirc_count(decoder) <= 0)
        {
            Error(error, errorSize, "No QR code detected; try better lighting");
            goto cleanup;
        }

        for (int index = 0; index < quirc_count(decoder); ++index)
        {
            struct quirc_code code = {};
            struct quirc_data data = {};
            quirc_extract(decoder, index, &code);
            if (quirc_decode(&code, &data) != QUIRC_SUCCESS)
                continue;
            if (IsPrintableText(reinterpret_cast<const char*>(data.payload),
                static_cast<unsigned>(data.payload_len)) &&
                data.payload_len + 1 <= static_cast<int>(outputSize))
            {
                std::memcpy(output, data.payload, data.payload_len);
                output[data.payload_len] = '\0';
                success = true;
                break;
            }
        }

        if (!success)
            Error(error, errorSize, "QR did not contain a supported HTTPS URL");

    cleanup:
        if (capturing)
            CAMU_StopCapture(PORT_CAM1);
        CAMU_Activate(SELECT_NONE);
        if (receiveEvent)
            svcCloseHandle(receiveEvent);
        camExit();
        if (decoder)
            quirc_destroy(decoder);
        if (frame)
            linearFree(frame);
        return success;
    }

    bool ScanHttpsUrl(char* output, unsigned outputSize, char* error, unsigned errorSize)
    {
        char payload[241] = {};
        if (!ScanText(payload, sizeof(payload), error, errorSize))
            return false;
        const unsigned length = static_cast<unsigned>(std::strlen(payload));
        if (!IsHttpsUrl(payload, length))
        {
            Error(error, errorSize, "QR did not contain a supported HTTPS URL");
            return false;
        }
        if (!output || outputSize <= length)
        {
            Error(error, errorSize, "QR URL output buffer is too small");
            return false;
        }
        std::memcpy(output, payload, length + 1);
        return true;
    }
}
