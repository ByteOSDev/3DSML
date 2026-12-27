#pragma once

#include <3ds.h>
#include <3ds/services/httpc.h>
#include <cstddef>

namespace Network
{
    struct CertificateFailureSample
    {
        unsigned pemIndex = 0; // 1-based position in cacert.pem
        unsigned derSize = 0;
        Result result = 0;
    };

    struct CertificateLoadStats
    {
        unsigned builtInCertificatesAdded = 0;
        unsigned builtInAddFailures = 0;
        unsigned pemCertificatesSeen = 0;
        unsigned pemCertificatesDecoded = 0;
        unsigned pemCertificatesAdded = 0;
        unsigned decodeFailures = 0;
        unsigned encodedTooLarge = 0;
        unsigned derTooLarge = 0;
        unsigned serviceAddFailures = 0;
        Result firstServiceError = 0;
        unsigned failureSampleCount = 0;
        CertificateFailureSample failureSamples[4] = {};
        unsigned githubRootPosition = 0;
        unsigned githubIntermediatePosition = 0;
        unsigned githubIssuingPosition = 0;
        bool githubRootFound = false;
        bool githubRootAdded = false;
        bool githubIntermediateFound = false;
        bool githubIntermediateAdded = false;
        bool githubIssuingFound = false;
        bool githubIssuingAdded = false;
        bool bundleAvailable = false;
    };

    // Adds the console's built-in roots plus certificates from Luma3DS's
    // optional PEM bundle. TLS verification remains enabled.
    Result AddTrustedCertificates(httpcContext* context);
    const CertificateLoadStats& GetCertificateLoadStats();
    // Formats the most recent context's certificate-loader counters and the
    // first four PEM registration failures for a user-visible TLS diagnostic.
    void FormatCertificateLoadDiagnostics(char* output, std::size_t capacity,
        Result requestResult);
    unsigned TrustedCertificateCount();
    unsigned LumaBundleCertificateCount();
    bool LumaBundleAvailable();
}
