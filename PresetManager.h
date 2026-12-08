#ifndef PRESETMANAGER_H
#define PRESETMANAGER_H

#include "CleanerTypes.h"
#include <String.h>
#include <vector>

class PresetManager {
public:
    static BString GetPresetsDir();
    static std::vector<BString> ListCustomPresets();
    static bool SavePreset(const char* name, const std::vector<CleanRule>& rules);
    static bool LoadPreset(const char* name, std::vector<CleanRule>& rules);
    static void ApplyDefaultSafePreset(std::vector<CleanRule>& rules);
};

#endif
