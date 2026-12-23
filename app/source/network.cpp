#include "network.hpp"

#include <cstdio>
#include <cstring>

namespace
{
    constexpr const char* LUMA_CA_BUNDLE = "sdmc:/config/ssl/cacert.pem";

    int Base64Value(char value)
    {
        if (value >= 'A' && value <= 'Z') return value - 'A';
        if (value >= 'a' && value <= 'z') return value - 'a' + 26;
        if (value >= '0' && value <= '9') return value - '0' + 52;
        if (value == '+') return 62;
        if (value == '/') return 63;
        return -1;
    }

    bool DecodeBase64(const char* input, u8* output, size_t capacity, u32* decodedSize)
    {
        unsigned accumulator = 0;
        unsigned bits = 0;
        size_t written = 0;
        for (const char* cursor = input; *cursor; ++cursor)
        {
            if (*cursor == '=')
                break;
            const int value = Base64Value(*cursor);
            if (value < 0)
                continue;
            accumulator = (accumulator << 6) | static_cast<unsigned>(value);
            bits += 6;
            if (bits >= 8)
            {
                bits -= 8;
                if (written >= capacity)
                    return false;
                output[written++] = static_cast<u8>((accumulator >> bits) & 0xFF);
            }
        }
        if (decodedSize)
            *decodedSize = static_cast<u32>(written);
        return written > 0;
    }

    void AddLumaPemBundle(httpcContext* context)
    {
        FILE* file = std::fopen(LUMA_CA_BUNDLE, "rb");
        if (!file)
            return;

        char line[512] = {};
        char encoded[8192] = {};
        size_t encodedSize = 0;
        bool insideCertificate = false;
        u8 der[6144] = {};

        while (std::fgets(line, sizeof(line), file))
        {
            if (std::strstr(line, "-----BEGIN CERTIFICATE-----"))
            {
                insideCertificate = true;
                encodedSize = 0;
                encoded[0] = '\0';
                continue;
            }
            if (insideCertificate && std::strstr(line, "-----END CERTIFICATE-----"))
            {
                u32 derSize = 0;
                if (DecodeBase64(encoded, der, sizeof(der), &derSize))
                    httpcAddTrustedRootCA(context, der, derSize);
                insideCertificate = false;
                encodedSize = 0;
                continue;
            }
            if (!insideCertificate)
                continue;

            for (const char* cursor = line; *cursor; ++cursor)
            {
                if (*cursor == '\r' || *cursor == '\n' || *cursor == ' ' || *cursor == '\t')
                    continue;
                if (encodedSize + 1 >= sizeof(encoded))
                {
                    insideCertificate = false;
                    encodedSize = 0;
                    break;
                }
                encoded[encodedSize++] = *cursor;
                encoded[encodedSize] = '\0';
            }
        }

        std::fclose(file);
    }
}

namespace Network
{
    Result AddTrustedCertificates(httpcContext* context)
    {
        if (!context)
            return -1;

        Result result = httpcAddDefaultCert(context, SSLC_DefaultRootCert_CyberTrust);
        if (R_SUCCEEDED(result))
            result = httpcAddDefaultCert(context, SSLC_DefaultRootCert_AddTrust_External_CA);
        if (R_SUCCEEDED(result))
            result = httpcAddDefaultCert(context, SSLC_DefaultRootCert_COMODO);
        if (R_SUCCEEDED(result))
            result = httpcAddDefaultCert(context, SSLC_DefaultRootCert_USERTrust);
        if (R_SUCCEEDED(result))
            result = httpcAddDefaultCert(context, SSLC_DefaultRootCert_DigiCert_EV);
        if (R_SUCCEEDED(result))
            AddLumaPemBundle(context);
        return result;
    }
}
