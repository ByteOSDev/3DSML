#pragma once

namespace ThemeQR
{
    // Shows a live outer-camera preview and scans frames until a readable QR is found
    // or B is pressed. The output is NUL terminated and limited to the supplied buffer.
    bool ScanText(char* output, unsigned outputSize, char* error, unsigned errorSize);
    // HTTPS-only wrapper used by theme imports.
    bool ScanHttpsUrl(char* output, unsigned outputSize, char* error, unsigned errorSize);
}
