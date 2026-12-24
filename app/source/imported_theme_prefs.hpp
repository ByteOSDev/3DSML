#pragma once
#include <3ds.h>

namespace ImportedThemePrefs
{
    void Load();
    const char* ForModule(u8 module);
    const char* Global();
    void SetForModule(u8 module, const char* folderName);
    void SetGlobal(const char* folderName);
    void ClearReferences(const char* folderName);
}
