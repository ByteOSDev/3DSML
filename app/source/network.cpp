#include "network.hpp"

#include <cstdio>
#include <cstring>

namespace
{
    constexpr const char* LUMA_CA_BUNDLE = "sdmc:/config/ssl/cacert.pem";
    Network::CertificateLoadStats loadStats = {};

    enum class DecodeStatus
    {
        Success,
        InvalidOrEmpty,
        OutputTooSmall
    };

    void RecordServiceError(Result result)
    {
        if (R_FAILED(result) && R_SUCCEEDED(loadStats.firstServiceError))
            loadStats.firstServiceError = result;
    }

    int Base64Value(char value)
    {
        if (value >= 'A' && value <= 'Z') return value - 'A' + 26;
        if (value >= 'a' && value <= 'z') return value - 'a' + 26;
        if (value >= '0' && value <= '9') return value - '0' + 52;
        if (value == '+') return 62;
        if (value == '/') return 63;
        return -1;
    }

    DecodeStatus DecodeBase64(const char* input, u8* output, size_t capacity, u32* decodedSize)
    {
        unsigned accumulator = 0;
        unsigned bits = 0;
        size_t written = 0;
        bool sawValue = false;
        for (const char* cursor = input; *cursor; ++cursor)
        {
            if (*cursor == '=')
                break;
            const int value = Base64Value(*cursor);
            if (value < 0)
                continue;
            sawValue = true;
            accumulator = (accumulator << 6) | static_cast<unsigned>(value);
            bits += 6;
            if (bits >= 8)
            {
                bits -= 8;
                if (written >= capacity)
                    return DecodeStatus::OutputTooSmall;
                output[written++] = static_cast<u8>((accumulator >> bits) & 0xFF);
            }
        }
        if (decodedSize)
            *decodedSize = static_cast<u32>(written);
        return sawValue && written > 0 ? DecodeStatus::Success : DecodeStatus::InvalidOrEmpty;
    }

    void AddLumaPemBundle(httpcContext* context)
    {
        FILE* file = std::fopen(LUMA_CA_BUNDLE, "rb");
        if (!file)
        {
            loadStats.bundleAvailable = false;
            return;
        }
        loadStats.bundleAvailable = true;

        char line[512] = {};
        char encoded[8192] = {};
        size_t encodedSize = 0;
        bool insideCertificate = false;
        bool encodedTooLarge = false;
        u8 der[6144] = {};

        while (std::fgets(line, sizeof(line), file))
        {
            if (std::strstr(line, "-----BEGIN CERTIFICATE-----"))
            {
                if (insideCertificate)
                    ++loadStats.decodeFailures;
                insideCertificate = true;
                encodedTooLarge = false;
                encodedSize = 0;
                encoded[0] = '\0';
                ++loadStats.pemCertificatesSeen;
                continue;
            }
            if (insideCertificate && std::strstr(line, "-----END CERTIFICATE-----"))
            {
                if (encodedTooLarge)
                {
                    ++loadStats.encodedTooLarge;
                }
                else
                {
                    u32 derSize = 0;
                    const DecodeStatus decoded = DecodeBase64(encoded, der, sizeof(der), &derSize);
                    if (decoded == DecodeStatus::OutputTooSmall)
                        ++loadStats.derTooLarge;
                    else if (decoded != DecodeStatus::Success)
                        ++loadStats.decodeFailures;
                    else
                    {
                        ++loadStats.pemCertificatesDecoded;
                        const Result result = httpcAddTrustedRootCA(context, der, derSize);
                        if (R_SUCCEEDED(result))
                            ++loadStats.pemCertificatesAdded;
                        else
                        {
                            ++loadStats.serviceAddFailures;
                            RecordServiceError(result);
                        }
                    }
                }
                insideCertificate = false;
                encodedTooLarge = false;
                encodedSize = 0;
                continue;
            }
            if (!insideCertificate || encodedTooLarge)
                continue;

            for (const char* cursor = line; *cursor; ++cursor)
            {
                if (*cursor == '\r' || *cursor == '\n' || *cursor == ' ' || *cursor == '\t')
                    continue;
                if (encodedSize + 1 >= sizeof(encoded))
                {
                    encodedTooLarge = true;
                    encoded[0] = '\0';
                    encodedSize = 0;
                    break;
                }
                encoded[encodedSize++] = *cursor;
                encoded[encodedSize] = '\0';
            }
        }

        if (insideCertificate)
        {
            if (encodedTooLarge)
                ++loadStats.encodedTooLarge;
            else
                ++loadStats.decodeFailures;
        }
        std::fclose(file);
    }
}

namespace Network
{
    const CertificateLoadStats& GetCertificateLoadStats()
    {
        return loadStats;
    }

    unsigned TrustedCertificateCount()
    {
        return loadStats.builtInCertificatesAdded + loadStats.pemCertificatesAdded;
    }

    unsigned LumaBundleCertificateCount()
    {
        return loadStats.pemCertificatesAdded;
    }

    bool LumaBundleAvailable()
    {
        return loadStats.bundleAvailable;
    }

    Result AddTrustedCertificates(httpcContext* context)
    {
        if (!context)
            return -1;

        // All counters describe only the current HTTP context.
        loadStats = {};

        const SSLC_DefaultRootCert roots[] = {
            SSLC_DefaultRootCert_CyberTrust,
            SSLC_DefaultRootCert_AddTrust_External_CA,
            SSLC_DefaultRootCert_COMODO,
            SSLC_DefaultRootCert_USERTrust,
            SSLC_DefaultRootCert_DigiCert_EV
        };
        for (const SSLC_DefaultRootCert root : roots)
        {
            const Result result = httpcAddDefaultCert(context, root);
            if (R_SUCCEEDED(result))
                ++loadStats.builtInCertificatesAdded;
            else
            {
                ++loadStats.builtInAddFailures;
                RecordServiceError(result);
            }
        }

        AddLumaPemBundle(context);

        // Preserve certificate verification. A partially populated trust
        // store is still usable, so only fail when no certificate was added.
        const unsigned totalAdded = loadStats.builtInCertificatesAdded +
            loadStats.pemCertificatesAdded;
        return totalAdded > 0 ? 0 :
            (R_FAILED(loadStats.firstServiceError) ? loadStats.firstServiceError : -1);
    }
}
