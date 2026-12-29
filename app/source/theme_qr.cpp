#include "theme_qr.hpp"
#include "ui.hpp"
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
    constexpr int TEXTURE_WIDTH = 512;
    constexpr int TEXTURE_HEIGHT = 256;
    constexpr u32 CAMERA_BYTES = CAMERA_WIDTH * CAMERA_HEIGHT * 2;
    constexpr u64 CAMERA_TIMEOUT = 1000000000ULL;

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

    bool UploadPreview(C3D_Tex* texture, C2D_Image* image,
        Tex3DS_SubTexture* sub, const u8* frame, u16* tiled)
    {
        if (!texture || !image || !sub || !frame || !tiled)
            return false;

        std::memset(tiled, 0, TEXTURE_WIDTH * TEXTURE_HEIGHT * sizeof(u16));
        const u16* source = reinterpret_cast<const u16*>(frame);
        for (int y = 0; y < CAMERA_HEIGHT; ++y)
            for (int x = 0; x < CAMERA_WIDTH; ++x)
            {
                const unsigned tile = (y / 8) * (TEXTURE_WIDTH / 8) + (x / 8);
                const unsigned pixel = tile * 64 + (y % 8) * 8 + (x % 8);
                tiled[pixel] = source[y * CAMERA_WIDTH + x];
            }

        C3D_TexUpload(texture, tiled);
        sub->left = 0.0f;
        sub->right = static_cast<float>(CAMERA_WIDTH) / TEXTURE_WIDTH;
        sub->top = 0.0f;
        sub->bottom = static_cast<float>(CAMERA_HEIGHT) / TEXTURE_HEIGHT;
        sub->width = CAMERA_WIDTH;
        sub->height = CAMERA_HEIGHT;
        image->tex = texture;
        image->subtex = sub;
        return true;
    }

    void DrawPreview(C2D_Image image, const UI::Palette& colors)
    {
        UI::BeginFrame();
        C2D_TargetClear(UI::TopTarget(), colors.background);
        C2D_SceneBegin(UI::TopTarget());
        UI::SetStereoOffset(-1.0f);
        UI::DrawThemeBackground(true);
        UI::DrawStatusBar();
        UI::DrawCenteredText("QR scanner", 200, 76, 0.78f, colors.ink);
        UI::DrawCenteredText("Point the outer camera at a QR code", 200, 116, 0.38f, colors.muted);

        C2D_TargetClear(UI::TopRightTarget(), colors.background);
        C2D_SceneBegin(UI::TopRightTarget());
        UI::SetStereoOffset(1.0f);
        UI::DrawThemeBackground(true);
        UI::DrawStatusBar();
        UI::DrawCenteredText("QR scanner", 200, 76, 0.78f, colors.ink);
        UI::DrawCenteredText("Scanning automatically", 200, 116, 0.42f, colors.muted);

        C2D_TargetClear(UI::BottomTarget(), colors.background);
        C2D_SceneBegin(UI::BottomTarget());
        UI::SetStereoOffset(0.0f);
        C2D_DrawImageAt(image, 0.0f, 0.0f, 0.0f);
        UI::FillRect(0, 211, 320, 29, C2D_Color32(0, 0, 0, 190));
        UI::DrawText("B Cancel", 12, 218, 0.38f, C2D_Color32(255, 255, 255, 255));
        UI::EndFrame();
        UI::SetStereoOffset(0.0f);
        gspWaitForVBlank();
    }

    bool DecodeFrame(struct quirc* decoder, const u8* frame,
        char* output, unsigned outputSize)
    {
        int width = 0;
        int height = 0;
        u8* grayscale = quirc_begin(decoder, &width, &height);
        if (!grayscale || width != CAMERA_WIDTH || height != CAMERA_HEIGHT)
            return false;

        for (int y = 0; y < CAMERA_HEIGHT; ++y)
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
        quirc_end(decoder);

        const int count = quirc_count(decoder);
        for (int index = 0; index < count; ++index)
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
                return true;
            }
        }
        return false;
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
        u16* tiled = static_cast<u16*>(linearAlloc(TEXTURE_WIDTH * TEXTURE_HEIGHT * sizeof(u16)));
        struct quirc* decoder = quirc_new();
        C3D_Tex texture = {};
        Tex3DS_SubTexture sub = {};
        C2D_Image preview = {};
        Handle receiveEvent = 0;
        bool capturing = false;
        bool textureReady = false;
        bool success = false;
        bool cancelled = false;

        if (!frame || !tiled || !decoder ||
            quirc_resize(decoder, CAMERA_WIDTH, CAMERA_HEIGHT) < 0)
        {
            Error(error, errorSize, "Not enough memory for QR scanning");
            goto cleanup;
        }
        if (!C3D_TexInit(&texture, TEXTURE_WIDTH, TEXTURE_HEIGHT, GPU_RGB565))
        {
            Error(error, errorSize, "Could not create camera preview texture");
            goto cleanup;
        }
        textureReady = true;
        C3D_TexSetFilter(&texture, GPU_NEAREST, GPU_NEAREST);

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

        while (aptMainLoop() && !success && !cancelled)
        {
            receiveEvent = 0;
            if (R_FAILED(CAMU_SetReceiving(&receiveEvent, frame, PORT_CAM1,
                CAMERA_BYTES, static_cast<s16>(CAMERA_BYTES))))
            {
                Error(error, errorSize, "Could not receive camera frame");
                break;
            }
            const Result waitResult = svcWaitSynchronization(receiveEvent, CAMERA_TIMEOUT);
            svcCloseHandle(receiveEvent);
            receiveEvent = 0;
            if (R_FAILED(waitResult))
            {
                Error(error, errorSize, "Camera frame timed out");
                break;
            }

            hidScanInput();
            if (hidKeysDown() & KEY_B)
            {
                cancelled = true;
                break;
            }

            if (!UploadPreview(&texture, &preview, &sub, frame, tiled))
            {
                Error(error, errorSize, "Could not update camera preview");
                break;
            }
            DrawPreview(preview, UI::Colors());
            success = DecodeFrame(decoder, frame, output, outputSize);
        }

        if (cancelled)
            Error(error, errorSize, "QR scan cancelled");
        else if (!success && (!error || !error[0]))
            Error(error, errorSize, "No readable QR code detected");

    cleanup:
        if (capturing)
            CAMU_StopCapture(PORT_CAM1);
        CAMU_Activate(SELECT_NONE);
        if (receiveEvent)
            svcCloseHandle(receiveEvent);
        camExit();
        if (textureReady)
            C3D_TexDelete(&texture);
        if (decoder)
            quirc_destroy(decoder);
        if (tiled)
            linearFree(tiled);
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
