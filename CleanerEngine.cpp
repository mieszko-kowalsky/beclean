#include "ProgressWindow.h"
#include <OS.h>
#include "Lang.h"
#include "CleanerEngine.h"
#include <Directory.h>
#include <Entry.h>
#include <Path.h>
#include <File.h>
#include <FindDirectory.h>
#include <VolumeRoster.h>
#include <Volume.h>
#include <algorithm>
#include <set>
#include <string>
#include <cctype>
#include <sys/stat.h>
#include <unistd.h>

static bool PathExists(const char* path) { return BEntry(path).Exists(); }

static std::string ToLowerStr(const char* s) {
    std::string out(s);
    for (char& c : out) c = (char)std::tolower((unsigned char)c);
    return out;
}

static void ScanPathStats(const char* path, CleanRule& rule, bool addRootTarget) {
    BEntry entry(path);
    if (!entry.Exists()) return;
    if (addRootTarget) {
        struct stat st;
        off_t sz = (!entry.IsDirectory() && stat(path, &st) == 0) ? st.st_size : 0;
        rule.targets.push_back({path, sz, entry.IsDirectory()});
    }
    if (!entry.IsDirectory()) {
        struct stat st;
        if (stat(path, &st) == 0) { rule.fileCount++; rule.totalSize += st.st_size; }
        return;
    }
    BDirectory dir(path); BEntry child;
    while (dir.InitCheck() == B_OK && dir.GetNextEntry(&child) == B_OK) {
        char name[B_FILE_NAME_LENGTH]; child.GetName(name);
        if (strcmp(name, ".") == 0 || strcmp(name, "..") == 0) continue;
        BPath cp; child.GetPath(&cp);
        if (child.IsDirectory()) rule.folderCount++;
        ScanPathStats(cp.Path(), rule, false);
    }
}

static void ScanDirChildren(const char* dirPath, CleanRule& rule) {
    BDirectory dir(dirPath); BEntry entry;
    while (dir.InitCheck() == B_OK && dir.GetNextEntry(&entry) == B_OK) {
        char name[B_FILE_NAME_LENGTH]; entry.GetName(name);
        if (strcmp(name, ".") == 0 || strcmp(name, "..") == 0) continue;
        BPath p; entry.GetPath(&p);
        if (entry.IsDirectory()) rule.folderCount++;
        ScanPathStats(p.Path(), rule, true);
    }
}

static void ScanOrphanSettings(CleanRule& rule) {
    // Zbieramy nazwy wszystkich zainstalowanych aplikacji i binariów
    std::set<std::string> installed;
    const char* appDirs[] = {
        "/system/apps", "/system/bin", "/system/preferences",
        "/boot/home/config/apps", "/boot/home/config/bin",
        "/boot/home/config/non-packaged/apps", "/boot/home/config/non-packaged/bin"
    };
    for (const char* d : appDirs) {
        BDirectory dir(d); BEntry e;
        while (dir.InitCheck() == B_OK && dir.GetNextEntry(&e) == B_OK) {
            char n[B_FILE_NAME_LENGTH]; e.GetName(n);
            installed.insert(ToLowerStr(n));
        }
    }

    // Biała lista katalogów systemowych Haiku w config/settings
    const std::set<std::string> sysWhitelist = {
        "tracker", "deskbar", "kernel", "network", "mail", "media", "global",
        "beclean", "mozilla", "webpositive", "falkon", "otter", "haikudepot",
        "mediaplayer", "be", "fonts", "keymaps", "locale", "printers", "screensavers",
        "shortcuts", "sounds", "time", "virtualmemory", "workspaces", "package-daemon",
        "qt", "gtk-3.0", "fontconfig", "pulse", "mesa_shader_cache", "ssh", "gnupg"
    };

    BDirectory setDir("/boot/home/config/settings");
    BEntry entry;
    while (setDir.InitCheck() == B_OK && setDir.GetNextEntry(&entry) == B_OK) {
        if (!entry.IsDirectory()) continue;
        char name[B_FILE_NAME_LENGTH]; entry.GetName(name);
        if (name[0] == '.') continue;
        std::string low = ToLowerStr(name);
        if (sysWhitelist.count(low) || installed.count(low)) continue;

        BPath p; entry.GetPath(&p);
        rule.folderCount++;
        ScanPathStats(p.Path(), rule, true);
    }
}

static std::vector<BString> FindGeckoProfiles(const char* baseDir) {
    std::vector<BString> profiles;
    BString subProfiles(baseDir);
    subProfiles << "/Profiles";
    const char* roots[] = { baseDir, subProfiles.String() };
    for (const char* root : roots) {
        BDirectory dir(root); BEntry entry;
        while (dir.InitCheck() == B_OK && dir.GetNextEntry(&entry) == B_OK) {
            if (!entry.IsDirectory()) continue;
            char name[B_FILE_NAME_LENGTH]; entry.GetName(name);
            if (strcmp(name, ".") == 0 || strcmp(name, "..") == 0
                || strcmp(name, "Profiles") == 0
                || strcmp(name, "Profile Groups") == 0)
                continue;
            BPath p; entry.GetPath(&p);
            profiles.push_back(p.Path());
        }
    }
    return profiles;
}

std::vector<CleanRule> CleanerEngine::BuildDetectedRules() {
    std::vector<CleanRule> rules = {
        {RULE_PKG_STATES,           "System", TR("Previous system states (keep 2)", "Previous system states (zostawia 2)"), false, false, 0, 0, 0, {}},
        {RULE_TEMP_FILES,           "System", "Temporary files (/boot/system/var/tmp)",              true,  false, 0, 0, 0, {}},
        {RULE_TRASH,                "System", TR("Trashed items (all volumes)", "Trashed items (wszystkie dyski)"),     false, false, 0, 0, 0, {}},
        {RULE_CUSTOM_QUERIES,       "System", "Custom queries (Tracker)",            false, false, 0, 0, 0, {}},
        {RULE_SYSTEM_LOGS,          "System", "System logs (/var/log)",              true,  false, 0, 0, 0, {}},
        {RULE_BASH_HISTORY,         "System", "Bash history",                        false, true,  0, 0, 0, {}},
        {RULE_HAIKUDEPOT_CACHE,     "System", "HaikuDepot cache",                    true,  false, 0, 0, 0, {}},
        {RULE_OTHER_CACHE,          "System", "Other applications cache",            true,  false, 0, 0, 0, {}},
        {RULE_ORPHAN_SETTINGS,      "System", TR("Orphaned app settings (check log!)", "Orphaned app settings (sprawdź log!)"),false, true,  0, 0, 0, {}},
        {RULE_LOCATEDB,             "System", "locatedb (/var/db/locate.database)",  false, false, 0, 0, 0, {}},
        {RULE_MEDIAPLAYER_PLAYLIST, "System", "MediaPlayer Current playlist",        false, false, 0, 0, 0, {}},
        {RULE_RECENT_ITEMS,         "System", "Recent documents & folders",          false, false, 0, 0, 0, {}},
        {RULE_CRASH_REPORTS,        "System", "Crash reports (*.report)",            true,  false, 0, 0, 0, {}},
        {RULE_CORE_DUMPS,           "System", "Core dumps (*.core / core)",          true,  false, 0, 0, 0, {}}
    };
    if (PathExists("/boot/home/config/settings/Mozilla/Firefox")) {
        rules.push_back({RULE_FF_CACHE,     "Firefox", "Cache (cache2)",                true,  false, 0, 0, 0, {}});
        rules.push_back({RULE_FF_COOKIES,   "Firefox", TR("Cookies (cookies.sqlite)", "Pliki cookie (cookies.sqlite)"), false, true,  0, 0, 0, {}});
        rules.push_back({RULE_FF_HISTORY,   "Firefox", TR("History (places.sqlite)", "Historia (places.sqlite)"),      false, true,  0, 0, 0, {}});
        rules.push_back({RULE_FF_PASSWORDS, "Firefox", TR("Saved passwords (logins/key4)", "Zapisane hasła (logins/key4)"),  false, true,  0, 0, 0, {}});
        rules.push_back({RULE_FF_FORMS,     "Firefox", TR("Form history (formhistory)", "Dane formularzy (formhistory)"), false, true,  0, 0, 0, {}});
        rules.push_back({RULE_FF_SESSION,   "Firefox", TR("Session and open tabs", "Sesja i otwarte karty"),         false, true,  0, 0, 0, {}});
        rules.push_back({RULE_FF_SITE_DATA, "Firefox", TR("Site data (IndexedDB / localStorage)", "Dane witryn (IndexedDB / localStorage)"), false, true, 0, 0, 0, {}});
    }
    if (PathExists("/boot/home/config/settings/librewolf")) {
        rules.push_back({RULE_LW_CACHE,     "LibreWolf", "Cache (cache2)",                true,  false, 0, 0, 0, {}});
        rules.push_back({RULE_LW_COOKIES,   "LibreWolf", TR("Cookies (cookies.sqlite)", "Pliki cookie (cookies.sqlite)"), false, true,  0, 0, 0, {}});
        rules.push_back({RULE_LW_HISTORY,   "LibreWolf", TR("History (places.sqlite)", "Historia (places.sqlite)"),      false, true,  0, 0, 0, {}});
        rules.push_back({RULE_LW_PASSWORDS, "LibreWolf", TR("Saved passwords (logins/key4)", "Zapisane hasła (logins/key4)"),  false, true,  0, 0, 0, {}});
        rules.push_back({RULE_LW_FORMS,     "LibreWolf", TR("Form history (formhistory)", "Dane formularzy (formhistory)"), false, true,  0, 0, 0, {}});
        rules.push_back({RULE_LW_SESSION,   "LibreWolf", TR("Session and open tabs", "Sesja i otwarte karty"),         false, true,  0, 0, 0, {}});
        rules.push_back({RULE_LW_SITE_DATA, "LibreWolf", TR("Site data (IndexedDB / localStorage)", "Dane witryn (IndexedDB / localStorage)"), false, true, 0, 0, 0, {}});
    }
    if (PathExists("/boot/home/config/settings/WebPositive") || PathExists("/boot/home/config/cache/WebPositive")) {
        rules.push_back({RULE_WP_CACHE,   "WebPositive", "Cache",        true,  false, 0, 0, 0, {}});
        rules.push_back({RULE_WP_COOKIES, "WebPositive", TR("Cookies", "Pliki cookie"), false, true,  0, 0, 0, {}});
        rules.push_back({RULE_WP_HISTORY, "WebPositive", TR("History", "Historia"),     false, true,  0, 0, 0, {}});
        rules.push_back({RULE_WP_ICONS,   "WebPositive", TR("Site icons", "Ikony witryn"), false, false, 0, 0, 0, {}});
        rules.push_back({RULE_WP_SESSION, "WebPositive", TR("Session", "Sesja"),        false, true,  0, 0, 0, {}});
    }
    if (PathExists("/boot/home/config/settings/falkon")) {
        rules.push_back({RULE_FALKON_CACHE,   "Falkon", "Cache",        true,  false, 0, 0, 0, {}});
        rules.push_back({RULE_FALKON_COOKIES, "Falkon", TR("Cookies", "Pliki cookie"), false, true,  0, 0, 0, {}});
        rules.push_back({RULE_FALKON_HISTORY, "Falkon", TR("History", "Historia"),     false, true,  0, 0, 0, {}});
    }
    if (PathExists("/boot/home/config/settings/otter")) {
        rules.push_back({RULE_OTTER_CACHE,   "Otter Browser", "Cache",        true,  false, 0, 0, 0, {}});
        rules.push_back({RULE_OTTER_COOKIES, "Otter Browser", TR("Cookies", "Pliki cookie"), false, true,  0, 0, 0, {}});
        rules.push_back({RULE_OTTER_HISTORY, "Otter Browser", TR("History", "Historia"),     false, true,  0, 0, 0, {}});
    }
    if (PathExists("/boot/home/config/settings/NetSurf")) {
        rules.push_back({RULE_NS_COOKIES, "NetSurf", TR("Cookies", "Pliki cookie"), false, true, 0, 0, 0, {}});
        rules.push_back({RULE_NS_HISTORY, "NetSurf", TR("History", "Historia"),     false, true, 0, 0, 0, {}});
    }
    if (PathExists("/boot/home/config/settings/Qt/.config/qupzilla")) {
        rules.push_back({RULE_QUP_CACHE,   "QupZilla", "Cache",                       true,  false, 0, 0, 0, {}});
        rules.push_back({RULE_QUP_COOKIES, "QupZilla", TR("Cookies", "Pliki cookie"), false, true,  0, 0, 0, {}});
        rules.push_back({RULE_QUP_HISTORY, "QupZilla", TR("History", "Historia"),     false, true,  0, 0, 0, {}});
        rules.push_back({RULE_QUP_STORAGE, "QupZilla", "LocalStorage",                false, true,  0, 0, 0, {}});
    }
    return rules;
}

void CleanerEngine::ScanRules(std::vector<CleanRule>& rules) {
    std::vector<BString> ffProfiles = FindGeckoProfiles("/boot/home/config/settings/Mozilla/Firefox");
    std::vector<BString> lwProfiles = FindGeckoProfiles("/boot/home/config/settings/librewolf");
    const std::set<std::string> handledCaches = {"webpositive", "haikudepot", "mozilla", "falkon", "otter", "package-repositories"};

    for (auto& r : rules) {
        r.folderCount = 0; r.fileCount = 0; r.totalSize = 0; r.targets.clear();

        switch (r.id) {
            case RULE_PKG_STATES: {
                // Usuwamy WYŁĄCZNIE stare migawki state_* (zostawiając 2 najnowsze).
                // Nigdy nie dotykamy transaction-* (aktywne warstwy packagefs / menu Deskbar).
                const char* admin = "/system/packages/administrative";
                BDirectory dir(admin); std::vector<BString> states; BEntry e;
                while (dir.InitCheck() == B_OK && dir.GetNextEntry(&e) == B_OK) {
                    char n[B_FILE_NAME_LENGTH]; e.GetName(n); BString s(n);
                    if (s.StartsWith("state_")) states.push_back(s);
                }
                std::sort(states.begin(), states.end());
                if (states.size() > 2) {
                    for (size_t i = 0; i < states.size() - 2; ++i) {
                        BPath p(admin); p.Append(states[i].String()); r.folderCount++; ScanPathStats(p.Path(), r, true);
                    }
                }
                break;
            }
            case RULE_TEMP_FILES:
                ScanDirChildren("/boot/system/var/tmp", r);
                break;
            case RULE_TRASH: {
                BVolumeRoster vr; BVolume v;
                while (vr.GetNextVolume(&v) == B_OK) {
                    if (v.IsReadOnly() || !v.IsPersistent()) continue;
                    BPath tp;
                    if (find_directory(B_TRASH_DIRECTORY, &tp, false, &v) == B_OK) ScanDirChildren(tp.Path(), r);
                }
                break;
            }
            case RULE_CUSTOM_QUERIES:
                ScanDirChildren("/boot/home/config/settings/Tracker/queries", r);
                ScanDirChildren("/boot/home/queries", r);
                break;
            case RULE_SYSTEM_LOGS: {
                BDirectory dir("/var/log"); BEntry e;
                while (dir.InitCheck() == B_OK && dir.GetNextEntry(&e) == B_OK) {
                    char n[B_FILE_NAME_LENGTH]; e.GetName(n); BString s(n);
                    if (s == "." || s == ".." || s == "syslog") continue;
                    BPath p; e.GetPath(&p);
                    if (e.IsDirectory()) r.folderCount++;
                    ScanPathStats(p.Path(), r, true);
                }
                break;
            }
            case RULE_BASH_HISTORY:
                ScanPathStats("/boot/home/config/settings/bash_history", r, true);
                ScanPathStats("/boot/home/.bash_history", r, true);
                break;
            case RULE_HAIKUDEPOT_CACHE: ScanDirChildren("/boot/home/config/cache/HaikuDepot", r); break;
            case RULE_OTHER_CACHE: {
                // Skanujemy wyłącznie bezpieczne podkatalogi cache aplikacji użytkownika (nie ruszamy cache'u systemowego Deskbar/package_daemon)
                const char* safeAppCaches[] = {
                    "/boot/home/config/cache/thumbnails",
                    "/boot/home/config/cache/mesa_shader_cache",
                    "/boot/home/config/cache/gimp",
                    "/boot/home/config/cache/gegl-0.4",
                    "/boot/home/config/cache/babl",
                    "/boot/home/config/cache/geany",
                    "/boot/home/config/cache/vlc",
                    "/boot/home/config/cache/qmmp",
                    "/boot/home/config/cache/pip",
                    "/boot/home/config/cache/ccache",
                    "/boot/home/.cache/thumbnails",
                    "/boot/home/.cache/mesa_shader_cache",
                    "/boot/home/.cache/pip"
                };
                for (const char* sc : safeAppCaches) {
                    ScanDirChildren(sc, r);
                }
                break;
            }
            case RULE_ORPHAN_SETTINGS: ScanOrphanSettings(r); break;
            case RULE_LOCATEDB: ScanPathStats("/boot/system/var/locatedb", r, true); break;
            case RULE_MEDIAPLAYER_PLAYLIST: ScanPathStats("/boot/home/config/settings/MediaPlayer Current Playlist", r, true); break;
            case RULE_RECENT_ITEMS:
                ScanDirChildren("/boot/home/config/settings/Tracker/RecentDocuments", r);
                ScanDirChildren("/boot/home/config/settings/Tracker/RecentFolders", r);
                break;
            case RULE_CRASH_REPORTS:
            case RULE_CORE_DUMPS: {
                const char* dirs[] = {"/boot/home/Desktop", "/boot/home"};
                for (const char* d : dirs) {
                    BDirectory dir(d); BEntry e;
                    while (dir.InitCheck() == B_OK && dir.GetNextEntry(&e) == B_OK) {
                        char n[B_FILE_NAME_LENGTH]; e.GetName(n); BString s(n);
                        bool match = (r.id == RULE_CRASH_REPORTS) ? s.EndsWith(".report") : (s.EndsWith(".core") || s == "core");
                        if (match && !e.IsDirectory()) { BPath p; e.GetPath(&p); ScanPathStats(p.Path(), r, true); }
                    }
                }
                break;
            }
            case RULE_FF_CACHE:
                for (const auto& prof : ffProfiles) {
                    BPath p1(prof.String()); p1.Append("cache2"); ScanDirChildren(p1.Path(), r);
                    BPath p2(prof.String()); p2.Append("startupCache"); ScanDirChildren(p2.Path(), r);
                    BPath p3(prof.String()); p3.Append("shader-cache"); ScanDirChildren(p3.Path(), r);
                }
                break;
            case RULE_FF_SITE_DATA:
                for (const auto& prof : ffProfiles) {
                    BPath p1(prof.String()); p1.Append("storage"); p1.Append("default"); ScanDirChildren(p1.Path(), r);
                    BPath p2(prof.String()); p2.Append("webappsstore.sqlite"); ScanPathStats(p2.Path(), r, true);
                }
                break;
            case RULE_LW_CACHE:
                for (const auto& prof : lwProfiles) {
                    BPath p1(prof.String()); p1.Append("cache2"); ScanDirChildren(p1.Path(), r);
                    BPath p2(prof.String()); p2.Append("startupCache"); ScanDirChildren(p2.Path(), r);
                    BPath p3(prof.String()); p3.Append("shader-cache"); ScanDirChildren(p3.Path(), r);
                }
                break;
            case RULE_LW_COOKIES:
                for (const auto& prof : lwProfiles) { BPath p(prof.String()); p.Append("cookies.sqlite"); ScanPathStats(p.Path(), r, true); }
                break;
            case RULE_LW_HISTORY:
                for (const auto& prof : lwProfiles) { BPath p(prof.String()); p.Append("places.sqlite"); ScanPathStats(p.Path(), r, true); }
                break;
            case RULE_LW_PASSWORDS:
                for (const auto& prof : lwProfiles) {
                    BPath p1(prof.String()); p1.Append("logins.json"); ScanPathStats(p1.Path(), r, true);
                    BPath p2(prof.String()); p2.Append("key4.db"); ScanPathStats(p2.Path(), r, true);
                }
                break;
            case RULE_LW_FORMS:
                for (const auto& prof : lwProfiles) { BPath p(prof.String()); p.Append("formhistory.sqlite"); ScanPathStats(p.Path(), r, true); }
                break;
            case RULE_LW_SESSION:
                for (const auto& prof : lwProfiles) {
                    BPath p1(prof.String()); p1.Append("sessionstore.jsonlz4"); ScanPathStats(p1.Path(), r, true);
                    BPath p2(prof.String()); p2.Append("sessionstore-backups"); ScanDirChildren(p2.Path(), r);
                }
                break;
            case RULE_LW_SITE_DATA:
                for (const auto& prof : lwProfiles) {
                    BPath p1(prof.String()); p1.Append("storage"); p1.Append("default"); ScanDirChildren(p1.Path(), r);
                    BPath p2(prof.String()); p2.Append("webappsstore.sqlite"); ScanPathStats(p2.Path(), r, true);
                }
                break;
            case RULE_FF_COOKIES:
                for (const auto& prof : ffProfiles) { BPath p(prof.String()); p.Append("cookies.sqlite"); ScanPathStats(p.Path(), r, true); }
                break;
            case RULE_FF_HISTORY:
                for (const auto& prof : ffProfiles) { BPath p(prof.String()); p.Append("places.sqlite"); ScanPathStats(p.Path(), r, true); }
                break;
            case RULE_FF_PASSWORDS:
                for (const auto& prof : ffProfiles) {
                    BPath p1(prof.String()); p1.Append("logins.json"); ScanPathStats(p1.Path(), r, true);
                    BPath p2(prof.String()); p2.Append("key4.db"); ScanPathStats(p2.Path(), r, true);
                }
                break;
            case RULE_FF_FORMS:
                for (const auto& prof : ffProfiles) { BPath p(prof.String()); p.Append("formhistory.sqlite"); ScanPathStats(p.Path(), r, true); }
                break;
            case RULE_FF_SESSION:
                for (const auto& prof : ffProfiles) {
                    BPath p1(prof.String()); p1.Append("sessionstore.jsonlz4"); ScanPathStats(p1.Path(), r, true);
                    BPath p2(prof.String()); p2.Append("sessionstore-backups"); ScanDirChildren(p2.Path(), r);
                }
                break;
            case RULE_WP_CACHE:
                ScanDirChildren("/boot/home/config/settings/WebPositive/Cache", r);
                ScanDirChildren("/boot/home/config/cache/WebPositive", r);
                break;
            case RULE_WP_COOKIES: ScanPathStats("/boot/home/config/settings/WebPositive/Cookies", r, true); break;
            case RULE_WP_HISTORY: ScanPathStats("/boot/home/config/settings/WebPositive/BrowsingHistory", r, true); break;
            case RULE_WP_ICONS: ScanPathStats("/boot/home/config/settings/WebPositive/WebpageIcons.db", r, true); break;
            case RULE_WP_SESSION: ScanPathStats("/boot/home/config/settings/WebPositive/Session", r, true); break;
            case RULE_FALKON_CACHE: ScanDirChildren("/boot/home/config/cache/falkon", r); break;
            case RULE_FALKON_COOKIES: ScanPathStats("/boot/home/config/settings/falkon/profiles/default/cookies.db", r, true); break;
            case RULE_FALKON_HISTORY: ScanPathStats("/boot/home/config/settings/falkon/profiles/default/browsedata.db", r, true); break;
            case RULE_OTTER_CACHE: ScanDirChildren("/boot/home/config/cache/otter", r); break;
            case RULE_OTTER_COOKIES: ScanPathStats("/boot/home/config/settings/otter/cookies.dat", r, true); break;
            case RULE_OTTER_HISTORY: ScanPathStats("/boot/home/config/settings/otter/browsingHistory.sqlite", r, true); break;
            case RULE_NS_COOKIES: ScanPathStats("/boot/home/config/settings/NetSurf/Cookies", r, true); break;
            case RULE_NS_HISTORY: ScanPathStats("/boot/home/config/settings/NetSurf/URLs", r, true); break;
            case RULE_QUP_CACHE: ScanDirChildren("/boot/home/config/settings/Qt/.config/qupzilla/profiles/default/networkcache", r); break;
            case RULE_QUP_COOKIES: ScanPathStats("/boot/home/config/settings/Qt/.config/qupzilla/profiles/default/cookies.dat", r, true); break;
            case RULE_QUP_HISTORY: ScanPathStats("/boot/home/config/settings/Qt/.config/qupzilla/profiles/default/browsedata.db", r, true); break;
            case RULE_QUP_STORAGE: ScanDirChildren("/boot/home/config/settings/Qt/.config/qupzilla/profiles/default/LocalStorage", r); break;
        }
    }
}

static off_t DeleteRecursive(const char* path, int32& counter, BMessenger* target, volatile bool* cancelFlag) {
    if (cancelFlag && *cancelFlag) return 0;
    BEntry entry(path);
    if (!entry.Exists()) return 0;
    if (!entry.IsDirectory()) {
        struct stat st;
        off_t sz = (stat(path, &st) == 0) ? st.st_size : 0;
        entry.Remove();
        counter++;
        // Co 60 plików raportujemy postęp do okna i dajemy 2 ms oddechu dla systemu plików BFS
        if (counter % 60 == 0) {
            if (target) {
                BMessage msg(MSG_CLEAN_PROGRESS);
                msg.AddInt32("delta", 60);
                msg.AddString("current", path);
                target->SendMessage(&msg);
            }
            snooze(2000);
        }
        return sz;
    }
    off_t total = 0;
    BDirectory dir(path);
    BEntry child;
    while (dir.InitCheck() == B_OK && dir.GetNextEntry(&child) == B_OK) {
        if (cancelFlag && *cancelFlag) break;
        char name[B_FILE_NAME_LENGTH]; child.GetName(name);
        if (strcmp(name, ".") == 0 || strcmp(name, "..") == 0) continue;
        BPath cp; child.GetPath(&cp);
        total += DeleteRecursive(cp.Path(), counter, target, cancelFlag);
    }
    rmdir(path);
    return total;
}

BString CleanerEngine::FormatSize(off_t bytes) {
    BString out;
    if (bytes == 0) return "0 bytes";
    if (bytes >= 1024LL * 1024 * 1024)
        out.SetToFormat("%.2f GB", (double)bytes / (1024.0 * 1024.0 * 1024.0));
    else if (bytes >= 1024 * 1024)
        out.SetToFormat("%.2f MB", (double)bytes / (1024.0 * 1024.0));
    else if (bytes >= 1024)
        out.SetToFormat("%.1f KB", (double)bytes / 1024.0);
    else
        out.SetToFormat("%lld bytes", (long long)bytes);
    return out;
}

off_t CleanerEngine::CleanSelected(std::vector<CleanRule>& rules, BMessenger* progressTarget, volatile bool* cancelFlag) {
    off_t freed = 0;
    int32 counter = 0;
    for (auto& r : rules) {
        if (cancelFlag && *cancelFlag) break;
        if (!r.checked) continue;
        if (progressTarget) {
            BMessage msg(MSG_CLEAN_PROGRESS);
            msg.AddInt32("delta", 0);
            BString label; label << r.group << " -> " << r.name;
            msg.AddString("current", label.String());
            progressTarget->SendMessage(&msg);
        }
        for (const auto& t : r.targets) {
            if (cancelFlag && *cancelFlag) break;
            freed += DeleteRecursive(t.path.String(), counter, progressTarget, cancelFlag);
        }
    }
    if (progressTarget && (counter % 60) > 0) {
        BMessage msg(MSG_CLEAN_PROGRESS);
        msg.AddInt32("delta", counter % 60);
        progressTarget->SendMessage(&msg);
    }
    return freed;
}

bool CleanerEngine::WriteDryRunLog(const std::vector<CleanRule>& rules, CleanRule* singleRule, const char* logPath) {
    BFile file(logPath, B_WRITE_ONLY | B_CREATE_FILE | B_ERASE_FILE);
    if (file.InitCheck() != B_OK) return false;

    BString out;
    out << "====================================================================\n";
    out << TR("  BeClean - Diagnostic Report & Removal Preview (DRY-RUN)\n", "  BeClean - Raport Diagnostyczny i Podgląd Usunięcia (DRY-RUN)\n");
    out << "====================================================================\n\n";
    out << TR("DETECTED SYSTEM ISSUES & RECOMMENDATIONS:\n", "WYKRYTE PROBLEMY I ZALECENIA SYSTEMOWE:\n");

    bool anyProblem = false;
    for (const auto& r : rules) {
        if (r.id == RULE_PKG_STATES && r.folderCount > 0) {
            BString line;
            line.SetToFormat(TR("  * Redundant Haiku package states: %d old states (%s).\n", "  * Nadmiarowe stany pakietów Haiku: %d starych stanów (%s).\n"),
                r.folderCount, FormatSize(r.totalSize).String());
            out << line; anyProblem = true;
        }
        if (r.id == RULE_FF_CACHE && r.totalSize > 100 * 1024 * 1024) {
            BString line;
            line.SetToFormat(TR("  * Large Firefox cache: %s (%d files).\n", "  * Duży cache Firefoxa: %s (%d plików).\n"),
                FormatSize(r.totalSize).String(), r.fileCount);
            out << line; anyProblem = true;
        }
        if (r.id == RULE_CRASH_REPORTS && r.fileCount > 0) {
            BString line;
            line.SetToFormat(TR("  * Application crash reports (*.report): %d files.\n", "  * Raporty awarii programów (*.report): %d plików.\n"), r.fileCount);
            out << line; anyProblem = true;
        }
    }
    if (!anyProblem) out << TR("  * No critical system issues detected.\n", "  * Brak krytycznych problemów systemowych.\n");

    out << TR("\nDETAILED LIST OF FILES TO BE REMOVED:\n\n", "\nSZCZEGÓŁOWA LISTA PLIKÓW DO USUNIĘCIA:\n\n");
    off_t grandTotal = 0;
    int32 totalFiles = 0;

    for (const auto& r : rules) {
        if (singleRule && r.id != singleRule->id) continue;
        if (!singleRule && !r.checked) continue;
        if (r.targets.empty()) continue;

        BString header;
        header.SetToFormat(TR("--- %s :: %s [Folders: %d | Files: %d | Size: %s] ---\n", "--- %s :: %s [Foldery: %d | Pliki: %d | Rozmiar: %s] ---\n"),
            r.group.String(), r.name.String(), r.folderCount, r.fileCount, FormatSize(r.totalSize).String());
        out << header;

        for (const auto& t : r.targets)
            out << "    " << t.path << "\n";
        out << "\n";
        grandTotal += r.totalSize;
        totalFiles += r.fileCount;
    }

    BString summary;
    summary.SetToFormat(TR("DRY-RUN SUMMARY: %d files | Total space to free: %s\n",
                           "PODSUMOWANIE DRY-RUN: %d plików | Łącznie do zwolnienia: %s\n"),
                        totalFiles, FormatSize(grandTotal).String());
    out << "====================================================================\n"
        << summary
        << "====================================================================\n";

    file.Write(out.String(), out.Length());
    return true;
}
