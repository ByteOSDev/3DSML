#include "imported_theme_prefs.hpp"
#include <cstdio>
#include <cstring>
#include <sys/stat.h>

namespace
{
    constexpr const char* PATH = "sdmc:/3ds/3DSML/theme_assignments.dat";
    constexpr u32 MAGIC = 0x544D4C33;
    constexpr u8 VERSION = 1;
    struct DiskState { u32 magic; u8 version; char global[48]; char modules[9][48]; };
    char globalTheme[48] = {};
    char moduleThemes[9][48] = {};
    void Save()
    {
        mkdir("sdmc:/3ds", 0777);
        mkdir("sdmc:/3ds/3DSML", 0777);
        FILE* f = std::fopen(PATH, "wb");
        if (!f) return;
        DiskState d = {};
        d.magic = MAGIC; d.version = VERSION;
        std::memcpy(d.global, globalTheme, sizeof(d.global));
        std::memcpy(d.modules, moduleThemes, sizeof(d.modules));
        std::fwrite(&d, sizeof(d), 1, f);
        std::fclose(f);
    }
}
namespace ImportedThemePrefs
{
    void Load()
    {
        std::memset(globalTheme, 0, sizeof(globalTheme));
        std::memset(moduleThemes, 0, sizeof(moduleThemes));
        FILE* f = std::fopen(PATH, "rb");
        if (!f) return;
        DiskState d = {};
        const bool ok = std::fread(&d, sizeof(d), 1, f) == 1 &&
            d.magic == MAGIC && d.version == VERSION;
        std::fclose(f);
        if (!ok) return;
        std::memcpy(globalTheme, d.global, sizeof(globalTheme));
        std::memcpy(moduleThemes, d.modules, sizeof(moduleThemes));
        globalTheme[47] = 0;
        for (unsigned i=0;i<9;++i) moduleThemes[i][47] = 0;
    }
    const char* Global() { return globalTheme; }
    const char* ForModule(u8 module)
    {
        if (module < 9 && moduleThemes[module][0]) return moduleThemes[module];
        return globalTheme;
    }
    void SetGlobal(const char* name)
    {
        std::snprintf(globalTheme, sizeof(globalTheme), "%s", name ? name : "");
        Save();
    }
    void SetForModule(u8 module, const char* name)
    {
        if (module >= 9) return;
        std::snprintf(moduleThemes[module], sizeof(moduleThemes[module]), "%s", name ? name : "");
        Save();
    }
    void ClearReferences(const char* name)
    {
        if (!name || !*name) return;
        bool changed = false;
        if (std::strcmp(globalTheme, name) == 0) { globalTheme[0] = 0; changed = true; }
        for (unsigned i=0;i<9;++i)
            if (std::strcmp(moduleThemes[i], name) == 0) { moduleThemes[i][0] = 0; changed = true; }
        if (changed) Save();
    }
}
