#pragma once
#include <3ds.h>
#include <cstddef>
namespace HttpClient {
using DataCallback = bool (*)(void*, const u8*, std::size_t);
using ProgressCallback = bool (*)(void*, unsigned long long, unsigned long long);
struct Diagnostics { int curlCode=0; long httpStatus=0; long tlsVerifyResult=0; long redirectCount=0; unsigned long downloaded=0; long long contentLength=-1; bool callbackAborted=false; char error[160]={}; char effectiveUrl[256]={}; };
bool Get(const char*, const char*, unsigned long, DataCallback, void*, Diagnostics*, ProgressCallback = nullptr, void* = nullptr);
void FormatError(char*, std::size_t, const Diagnostics&, bool);
}
