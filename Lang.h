#ifndef LANG_H
#define LANG_H

enum AppLanguage {
    LANG_AUTO = 0,
    LANG_EN,
    LANG_PL
};

class Lang {
public:
    static void Init();
    static void SetLanguage(AppLanguage lang);
    static AppLanguage GetLanguageSetting() { return sSetting; }
    static bool IsPolish() { return sIsPolish; }
    static const char* Tr(const char* en, const char* pl);

private:
    static AppLanguage sSetting;
    static bool sIsPolish;
};

#define TR(en, pl) Lang::Tr(en, pl)

#endif
