#ifndef CLEANERENGINE_H
#define CLEANERENGINE_H
#include "CleanerTypes.h"

class CleanerEngine {
public:
    static std::vector<CleanRule> BuildDetectedRules();
    static void ScanRules(std::vector<CleanRule>& rules);
    static off_t CleanSelected(std::vector<CleanRule>& rules);
    static bool WriteDryRunLog(const std::vector<CleanRule>& rules, CleanRule* singleRule, const char* logPath);
    static BString FormatSize(off_t bytes);
};
#endif
