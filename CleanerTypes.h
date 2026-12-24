#ifndef CLEANERTYPES_H
#define CLEANERTYPES_H

#include <String.h>
#include <vector>

enum RuleId {
    RULE_PKG_STATES = 0,
    RULE_TEMP_FILES,
    RULE_TRASH,
    RULE_CUSTOM_QUERIES,
    RULE_SYSTEM_LOGS,
    RULE_BASH_HISTORY,
    RULE_HAIKUDEPOT_CACHE,
    RULE_LOCATEDB,
    RULE_MEDIAPLAYER_PLAYLIST,
    RULE_RECENT_ITEMS,
    RULE_CRASH_REPORTS,
    RULE_CORE_DUMPS,
    RULE_OTHER_CACHE,
    RULE_ORPHAN_SETTINGS,
    // Firefox
    RULE_FF_CACHE,
    RULE_FF_COOKIES,
    RULE_FF_HISTORY,
    RULE_FF_PASSWORDS,
    RULE_FF_FORMS,
    RULE_FF_SESSION,
    RULE_FF_SITE_DATA,
    // LibreWolf
    RULE_LW_CACHE,
    RULE_LW_COOKIES,
    RULE_LW_HISTORY,
    RULE_LW_PASSWORDS,
    RULE_LW_FORMS,
    RULE_LW_SESSION,
    RULE_LW_SITE_DATA,
    // WebPositive
    RULE_WP_CACHE,
    RULE_WP_COOKIES,
    RULE_WP_HISTORY,
    RULE_WP_ICONS,
    RULE_WP_SESSION,
    // Falkon
    RULE_FALKON_CACHE,
    RULE_FALKON_COOKIES,
    RULE_FALKON_HISTORY,
    // Otter Browser
    RULE_OTTER_CACHE,
    RULE_OTTER_COOKIES,
    RULE_OTTER_HISTORY,
    // NetSurf
    RULE_NS_COOKIES,
    RULE_NS_HISTORY,
    // QupZilla
    RULE_QUP_CACHE,
    RULE_QUP_COOKIES,
    RULE_QUP_HISTORY,
    RULE_QUP_STORAGE
};

struct TargetEntry {
    BString path;
    off_t size;
    bool isDir;
};

struct CleanRule {
    RuleId id;
    BString group;
    BString name;
    bool checked;
    bool dangerous;
    int32 folderCount;
    int32 fileCount;
    off_t totalSize;
    std::vector<TargetEntry> targets;
};

#endif
