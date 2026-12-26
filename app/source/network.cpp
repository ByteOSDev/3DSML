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
        const size_t length = std::strlen(input);
        if (length == 0 || (length % 4) != 0)
            return DecodeStatus::InvalidOrEmpty;

        size_t padding = 0;
        if (length && input[length - 1] == '=') ++padding;
        if (length > 1 && input[length - 2] == '=') ++padding;
        if (padding > 2)
            return DecodeStatus::InvalidOrEmpty;

        unsigned accumulator = 0;
        unsigned bits = 0;
        size_t written = 0;
        for (size_t i = 0; i < length; ++i)
        {
            if (input[i] == '=')
            {
                if (i < length - padding)
                    return DecodeStatus::InvalidOrEmpty;
                continue;
            }
            const int value = Base64Value(input[i]);
            if (value < 0 || i >= length - padding)
                return DecodeStatus::InvalidOrEmpty;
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
        return written > 0 ? DecodeStatus::Success : DecodeStatus::InvalidOrEmpty;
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
                            if (loadStats.failureSampleCount <
                                sizeof(loadStats.failureSamples) / sizeof(loadStats.failureSamples[0]))
                            {
                                Network::CertificateFailureSample& sample =
                                    loadStats.failureSamples[loadStats.failureSampleCount++];
                                sample.pemIndex = loadStats.pemCertificatesSeen;
                                sample.derSize = derSize;
                                sample.result = result;
                            }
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

    void FormatCertificateLoadDiagnostics(char* output, std::size_t capacity,
        Result requestResult)
    {
        if (!output || capacity == 0)
            return;

        const int written = std::snprintf(output, capacity,
            "TLS %08lX B%u-%u P%u/%u/%u D%u O%u A%u E%08lX%s",
            static_cast<unsigned long>(requestResult),
            loadStats.builtInCertificatesAdded, loadStats.builtInAddFailures,
            loadStats.pemCertificatesAdded, loadStats.pemCertificatesDecoded,
            loadStats.pemCertificatesSeen, loadStats.decodeFailures,
            loadStats.encodedTooLarge + loadStats.derTooLarge,
            loadStats.serviceAddFailures,
            static_cast<unsigned long>(loadStats.firstServiceError),
            loadStats.bundleAvailable ? "" : " NOFILE");
        if (written < 0 || static_cast<std::size_t>(written) >= capacity)
            return;

        std::size_t used = static_cast<std::size_t>(written);
        for (unsigned i = 0; i < loadStats.failureSampleCount; ++i)
        {
            const CertificateFailureSample& sample = loadStats.failureSamples[i];
            const int extra = std::snprintf(output + used, capacity - used,
                " F%u:%u:%08lX", sample.pemIndex, sample.derSize,
                static_cast<unsigned long>(sample.result));
            if (extra < 0 || static_cast<std::size_t>(extra) >= capacity - used)
                break;
            used += static_cast<std::size_t>(extra);
        }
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
