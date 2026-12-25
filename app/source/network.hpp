#pragma once

#include <3ds.h>
#include <3ds/services/httpc.h>

namespace Network
{
    // Adds the console's built-in roots plus certificates from Luma3DS's
    // optional PEM bundle. TLS verification remains enabled.
    Result AddTrustedCertificates(httpcContext* context);
    unsigned TrustedCertificateCount();
    unsigned LumaBundleCertificateCount();
    bool LumaBundleAvailable();
}
