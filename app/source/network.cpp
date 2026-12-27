#include "network.hpp"

#include <cstdio>
#include <cstring>
#include <3ds/services/soc.h>

namespace
{
    constexpr const char* LUMA_CA_BUNDLE = "sdmc:/config/ssl/cacert.pem";
    Network::CertificateLoadStats loadStats = {};
    static u32 socketBuffer[0x100000 / sizeof(u32)] __attribute__((aligned(0x1000))) = {};
    static LightLock socketLock = 1;
    static unsigned socketReferences = 0;
    static bool socketServiceReady = false;

    // Prioritize the two trust anchors present in the Luma/Mozilla bundle.
    // Sectigo DV E36 is an intermediate CA, not a root; the server must send
    // it as part of its certificate chain. Do not treat a missing intermediate
    // in cacert.pem as a missing trust anchor or promote it to a root.
    struct PriorityCertificate
    {
        const char* label;
        unsigned pemIndex = 0;
        u32 derSize = 0;
        Result result = 0;
        bool found = false;
        bool added = false;
        u8 der[6144] = {};
    };

    PriorityCertificate priorityCertificates[] = {
        { "USERTrust ECC Certification Authority" },
        { "Sectigo Public Server Authentication Root E46" }
    };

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

    void RecordPemServiceFailure(unsigned pemIndex, u32 derSize, Result result)
    {
        ++loadStats.serviceAddFailures;
        if (loadStats.failureSampleCount <
            sizeof(loadStats.failureSamples) / sizeof(loadStats.failureSamples[0]))
        {
            Network::CertificateFailureSample& sample =
                loadStats.failureSamples[loadStats.failureSampleCount++];
            sample.pemIndex = pemIndex;
            sample.derSize = derSize;
            sample.result = result;
        }
        RecordServiceError(result);
    }

    void FindPriorityCertificates(FILE* file)
    {
        for (PriorityCertificate& priority : priorityCertificates)
        {
            priority.pemIndex = 0;
            priority.derSize = 0;
            priority.result = 0;
            priority.found = false;
            priority.added = false;
        }

        std::rewind(file);
        // These scratch buffers live in static storage: nested certificate
        // loading plus the caller's transfer buffer can exceed the 3DS stack.
        static char line[512] = {};
        static char encoded[8192] = {};
        size_t encodedSize = 0;
        unsigned pemIndex = 0;
        int pendingPriority = -1;
        int activePriority = -1;
        bool encodedTooLarge = false;

        while (std::fgets(line, sizeof(line), file))
        {
            if (activePriority < 0)
            {
                for (unsigned i = 0; i < sizeof(priorityCertificates) / sizeof(priorityCertificates[0]); ++i)
                {
                    if (std::strstr(line, priorityCertificates[i].label))
                    {
                        pendingPriority = static_cast<int>(i);
                        break;
                    }
                }

                if (std::strstr(line, "-----BEGIN CERTIFICATE-----"))
                {
                    ++pemIndex;
                    if (pendingPriority >= 0)
                    {
                        activePriority = pendingPriority;
                        priorityCertificates[activePriority].pemIndex = pemIndex;
                        pendingPriority = -1;
                        encodedSize = 0;
                        encoded[0] = '\0';
                        encodedTooLarge = false;
                    }
                }
                continue;
            }

            if (std::strstr(line, "-----END CERTIFICATE-----"))
            {
                PriorityCertificate& priority = priorityCertificates[activePriority];
                if (!encodedTooLarge)
                {
                    u32 derSize = 0;
                    const DecodeStatus decoded = DecodeBase64(encoded, priority.der,
                        sizeof(priority.der), &derSize);
                    if (decoded == DecodeStatus::Success)
                    {
                        priority.derSize = derSize;
                        priority.found = true;
                    }
                }
                activePriority = -1;
                encodedSize = 0;
                encodedTooLarge = false;
                continue;
            }

            if (encodedTooLarge)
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
        std::rewind(file);
    }

    bool IsPriorityCertificate(const u8* der, u32 derSize)
    {
        for (const PriorityCertificate& priority : priorityCertificates)
        {
            if (priority.found && priority.derSize == derSize &&
                std::memcmp(priority.der, der, derSize) == 0)
                return true;
        }
        return false;
    }

    void AddPriorityCertificates(httpcContext* context)
    {
        for (PriorityCertificate& priority : priorityCertificates)
        {
            if (!priority.found)
                continue;

            priority.result = httpcAddTrustedRootCA(context, priority.der, priority.derSize);
            priority.added = R_SUCCEEDED(priority.result);
            if (priority.added)
                ++loadStats.pemCertificatesAdded;
            else
                RecordPemServiceFailure(priority.pemIndex, priority.derSize, priority.result);
        }

        loadStats.githubRootPosition = priorityCertificates[0].pemIndex;
        loadStats.githubRootFound = priorityCertificates[0].found;
        loadStats.githubRootAdded = priorityCertificates[0].added;
        loadStats.sectigoRootPosition = priorityCertificates[1].pemIndex;
        loadStats.sectigoRootFound = priorityCertificates[1].found;
        loadStats.sectigoRootAdded = priorityCertificates[1].added;
    }

    void SortFailureSamples()
    {
        for (unsigned i = 1; i < loadStats.failureSampleCount; ++i)
        {
            const Network::CertificateFailureSample current = loadStats.failureSamples[i];
            unsigned j = i;
            while (j > 0 && loadStats.failureSamples[j - 1].pemIndex > current.pemIndex)
            {
                loadStats.failureSamples[j] = loadStats.failureSamples[j - 1];
                --j;
            }
            loadStats.failureSamples[j] = current;
        }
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

        // Add both root certificates in the observed GitHub trust paths first.
        // The remaining bundle is still loaded afterward, with duplicates skipped.
        FindPriorityCertificates(file);
        AddPriorityCertificates(context);

        // Keep the PEM parser's large work buffers off the limited 3DS stack.
        // This loader is synchronous and is never called concurrently.
        static char line[512] = {};
        static char encoded[8192] = {};
        static u8 der[6144] = {};
        size_t encodedSize = 0;
        bool insideCertificate = false;
        bool encodedTooLarge = false;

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
                        if (!IsPriorityCertificate(der, derSize))
                        {
                            const Result result = httpcAddTrustedRootCA(context, der, derSize);
                            if (R_SUCCEEDED(result))
                                ++loadStats.pemCertificatesAdded;
                            else
                                RecordPemServiceFailure(loadStats.pemCertificatesSeen, derSize, result);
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
        SortFailureSamples();
    }
}

namespace Network
{
    bool AcquireSockets()
    {
        LightLock_Lock(&socketLock);
        if (!socketServiceReady)
        {
            const Result result = socInit(socketBuffer, sizeof(socketBuffer));
            if (R_FAILED(result))
            {
                LightLock_Unlock(&socketLock);
                return false;
            }
            socketServiceReady = true;
        }
        ++socketReferences;
        LightLock_Unlock(&socketLock);
        return true;
    }

    void ReleaseSockets()
    {
        // Keep SOC initialized until process exit; individual sockets close at their call sites.
        LightLock_Lock(&socketLock);
        if (socketReferences) --socketReferences;
        LightLock_Unlock(&socketLock);
    }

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
            "TLS %08lX B%u-%u P%u/%u/%u D%u O%u A%u E%08lX G%u%c S%u%c%s",
            static_cast<unsigned long>(requestResult),
            loadStats.builtInCertificatesAdded, loadStats.builtInAddFailures,
            loadStats.pemCertificatesAdded, loadStats.pemCertificatesDecoded,
            loadStats.pemCertificatesSeen, loadStats.decodeFailures,
            loadStats.encodedTooLarge + loadStats.derTooLarge,
            loadStats.serviceAddFailures,
            static_cast<unsigned long>(loadStats.firstServiceError),
            loadStats.githubRootPosition,
            !loadStats.githubRootFound ? '?' : (loadStats.githubRootAdded ? '+' : '-'),
            loadStats.sectigoRootPosition,
            !loadStats.sectigoRootFound ? '?' :
                (loadStats.sectigoRootAdded ? '+' : '-'),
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
