#include "network.hpp"

#include <cstdio>
#include <cstring>

namespace
{
    constexpr const char* LUMA_CA_BUNDLE = "sdmc:/config/ssl/cacert.pem";
    unsigned trustedCertificateCount = 0;
    unsigned lumaBundleCertificateCount = 0;
    bool lumaBundleAvailable = false;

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

    unsigned AddLumaPemBundle(httpcContext* context)
    {
        FILE* file = std::fopen(LUMA_CA_BUNDLE, "rb");
        if (!file)
        {
            lumaBundleAvailable = false;
            return 0;
        }
        lumaBundleAvailable = true;

        char line[512] = {};
        char encoded[8192] = {};
        size_t encodedSize = 0;
        bool insideCertificate = false;
        u8 der[6144] = {};
        unsigned added = 0;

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
                if (DecodeBase64(encoded, der, sizeof(der), &derSize) &&
                    R_SUCCEEDED(httpcAddTrustedRootCA(context, der, derSize)))
                    ++added;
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
        return added;
    }
}

namespace Network
{
    unsigned TrustedCertificateCount() { return trustedCertificateCount; }
    unsigned LumaBundleCertificateCount() { return lumaBundleCertificateCount; }
    bool LumaBundleAvailable() { return lumaBundleAvailable; }

    Result AddTrustedCertificates(httpcContext* context)
    {
        if (!context)
            return -1;

        // Diagnostics describe this request's context, not a process-wide
        // cumulative total. A cumulative count made repeated requests appear
        // to load 40, 80, or more roots even though each context receives the
        // same small built-in set.
        trustedCertificateCount = 0;
        lumaBundleCertificateCount = 0;
        lumaBundleAvailable = false;

        // Some system SSL databases do not contain every optional root. Try
        // each available root independently so one missing certificate does
        // not prevent later certificates from being attached to the request.
        const SSLC_DefaultRootCert roots[] = {
            SSLC_DefaultRootCert_CyberTrust,
            SSLC_DefaultRootCert_AddTrust_External_CA,
            SSLC_DefaultRootCert_COMODO,
            SSLC_DefaultRootCert_USERTrust,
            SSLC_DefaultRootCert_DigiCert_EV
        };
        unsigned added = 0;
        Result firstError = 0;
        for (const SSLC_DefaultRootCert root : roots)
        {
            const Result result = httpcAddDefaultCert(context, root);
            if (R_SUCCEEDED(result))
            {
                ++added;
                ++trustedCertificateCount;
            }
            else if (R_SUCCEEDED(firstError))
                firstError = result;
        }

        lumaBundleCertificateCount = AddLumaPemBundle(context);
        trustedCertificateCount += lumaBundleCertificateCount;
        added += lumaBundleCertificateCount;
        // Keep normal TLS certificate verification enabled. If no trusted
        // root could be loaded, return the first SSL service error.
        return added > 0 ? 0 : (R_FAILED(firstError) ? firstError : -1);
    }
}
