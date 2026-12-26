#pragma once

#include <3ds.h>
#include <3ds/services/httpc.h>

namespace Network
{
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
        bool bundleAvailable = false;
    };

    // Adds the console's built-in roots plus certificates from Luma3DS's
    // optional PEM bundle. TLS verification remains enabled.
    Result AddTrustedCertificates(httpcContext* context);
    const CertificateLoadStats& GetCertificateLoadStats();
    unsigned TrustedCertificateCount();
    unsigned LumaBundleCertificateCount();
    bool LumaBundleAvailable();
}
