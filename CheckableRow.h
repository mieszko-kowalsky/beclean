#ifndef CHECKABLEROW_H
#define CHECKABLEROW_H

#include <ColumnListView.h>
#include <ColumnTypes.h>
#include "CleanerTypes.h"

class CheckField : public BStringField {
public:
    CheckField(const char* string, bool checked, bool isGroup = false, bool dangerous = false);
    bool IsChecked() const { return fChecked; }
    void SetChecked(bool checked) { fChecked = checked; }
    bool IsGroup() const { return fIsGroup; }
    bool IsDangerous() const { return fDangerous; }

private:
    bool fChecked;
    bool fIsGroup;
    bool fDangerous;
};

class CheckColumn : public BStringColumn {
public:
    CheckColumn(const char* title, float width, float minWidth, float maxWidth, uint32 truncate);
    void DrawField(BField* field, BRect rect, BView* parent) override;
};

class RuleRow : public BRow {
public:
    RuleRow(const char* groupTitle);
    RuleRow(CleanRule* rule);

    CleanRule* GetRule() const { return fRule; }
    bool IsGroupHeader() const { return fRule == nullptr; }
    BString GetGroupName() const;
    bool IsGroupChecked() const;
    void SetGroupChecked(bool checked);
    void UpdateStats();
    void ToggleCheck();

private:
    CleanRule* fRule;
};

#endif
