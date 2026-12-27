#pragma once

namespace ThemeQR
{
    // Captures one frame from the outer camera and returns printable QR text.
    // The output is always NUL terminated and limited to the supplied buffer.
    bool ScanText(char* output, unsigned outputSize, char* error, unsigned errorSize);
    // HTTPS-only wrapper used by theme imports.
    bool ScanHttpsUrl(char* output, unsigned outputSize, char* error, unsigned errorSize);
}
