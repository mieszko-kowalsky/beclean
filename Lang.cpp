#include <Directory.h>
#include "Lang.h"
#include <LocaleRoster.h>
#include <Message.h>
#include <String.h>
#include <File.h>

AppLanguage Lang::sSetting = LANG_AUTO;
bool Lang::sIsPolish = false;

static bool DetectSystemPolish() {
    BMessage langs;
    if (BLocaleRoster::Default()->GetPreferredLanguages(&langs) == B_OK) {
        BString first;
        if (langs.FindString("language", 0, &first) == B_OK) {
            return first.StartsWith("pl");
        }
    }
    return false;
}

void Lang::Init() {
    sSetting = LANG_AUTO;
    BFile f("/boot/home/config/settings/BeClean/lang.cfg", B_READ_ONLY);
    if (f.InitCheck() == B_OK) {
        char buf[16] = {0};
        f.Read(buf, sizeof(buf) - 1);
        BString s(buf);
        s.Trim();
        if (s == "pl") sSetting = LANG_PL;
        else if (s == "en") sSetting = LANG_EN;
    }

    if (sSetting == LANG_PL) sIsPolish = true;
    else if (sSetting == LANG_EN) sIsPolish = false;
    else sIsPolish = DetectSystemPolish();
}

void Lang::SetLanguage(AppLanguage lang) {
    sSetting = lang;
    create_directory("/boot/home/config/settings/BeClean", 0755);
    BFile f("/boot/home/config/settings/BeClean/lang.cfg", B_WRITE_ONLY | B_CREATE_FILE | B_ERASE_FILE);
    if (f.InitCheck() == B_OK) {
        const char* val = (lang == LANG_PL) ? "pl" : (lang == LANG_EN ? "en" : "auto");
        f.Write(val, strlen(val));
    }
    if (sSetting == LANG_PL) sIsPolish = true;
    else if (sSetting == LANG_EN) sIsPolish = false;
    else sIsPolish = DetectSystemPolish();
}

const char* Lang::Tr(const char* en, const char* pl) {
    return sIsPolish ? pl : en;
}
