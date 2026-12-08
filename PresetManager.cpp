#include "PresetManager.h"
#include <Directory.h>
#include <Entry.h>
#include <File.h>
#include <Message.h>
#include <Path.h>

BString PresetManager::GetPresetsDir() {
    BString path("/boot/home/config/settings/BeClean/presets");
    create_directory(path.String(), 0755);
    return path;
}

std::vector<BString> PresetManager::ListCustomPresets() {
    std::vector<BString> list;
    BDirectory dir(GetPresetsDir().String());
    BEntry entry;
    while (dir.InitCheck() == B_OK && dir.GetNextEntry(&entry) == B_OK) {
        if (entry.IsDirectory()) continue;
        char name[B_FILE_NAME_LENGTH];
        entry.GetName(name);
        if (name[0] != '.') list.push_back(name);
    }
    return list;
}

void PresetManager::ApplyDefaultSafePreset(std::vector<CleanRule>& rules) {
    for (auto& r : rules) {
        r.checked = !r.dangerous;
    }
}

bool PresetManager::SavePreset(const char* name, const std::vector<CleanRule>& rules) {
    if (!name || strlen(name) == 0) return false;
    BPath path(GetPresetsDir().String());
    path.Append(name);

    BMessage msg('prst');
    for (const auto& r : rules) {
        if (r.checked) {
            msg.AddInt32("rule_id", (int32)r.id);
        }
    }

    BFile file(path.Path(), B_WRITE_ONLY | B_CREATE_FILE | B_ERASE_FILE);
    if (file.InitCheck() != B_OK) return false;
    return msg.Flatten(&file) == B_OK;
}

bool PresetManager::LoadPreset(const char* name, std::vector<CleanRule>& rules) {
    if (!name || strcmp(name, "Default (Bezpieczne)") == 0) {
        ApplyDefaultSafePreset(rules);
        return true;
    }

    BPath path(GetPresetsDir().String());
    path.Append(name);
    BFile file(path.Path(), B_READ_ONLY);
    if (file.InitCheck() != B_OK) return false;

    BMessage msg;
    if (msg.Unflatten(&file) != B_OK) return false;

    for (auto& r : rules) r.checked = false;

    int32 id;
    for (int32 i = 0; msg.FindInt32("rule_id", i, &id) == B_OK; ++i) {
        for (auto& r : rules) {
            if ((int32)r.id == id) {
                r.checked = true;
                break;
            }
        }
    }
    return true;
}
