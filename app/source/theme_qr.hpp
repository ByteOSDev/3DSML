#pragma once

namespace ThemeQR
{
    // Captures one frame from the outer camera and returns the first valid
    // HTTPS URL encoded in a QR symbol. The output is always NUL terminated.
    bool ScanHttpsUrl(char* output, unsigned outputSize, char* error, unsigned errorSize);
}
