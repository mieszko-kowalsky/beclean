#include "CheckableRow.h"
#include "CleanerEngine.h"
#include <View.h>

CheckField::CheckField(const char* string, bool checked, bool isGroup, bool dangerous)
    : BStringField(string),
      fChecked(checked),
      fIsGroup(isGroup),
      fDangerous(dangerous)
{
}

CheckColumn::CheckColumn(const char* title, float width, float minWidth, float maxWidth, uint32 truncate)
    : BStringColumn(title, width, minWidth, maxWidth, truncate)
{
}

void CheckColumn::DrawField(BField* _field, BRect rect, BView* parent) {
    CheckField* field = static_cast<CheckField*>(_field);
    if (!field) {
        BStringColumn::DrawField(_field, rect, parent);
        return;
    }

    float boxSize = 12.0f;
    float top = rect.top + (rect.Height() - boxSize) / 2.0f;
    BRect boxRect(rect.left + 4.0f, top, rect.left + 4.0f + boxSize, top + boxSize);

    rgb_color oldHigh = parent->HighColor();
    parent->SetHighColor(ui_color(B_CONTROL_BORDER_COLOR));
    parent->StrokeRect(boxRect);

    if (field->IsChecked()) {
        float l = boxRect.left + 2.0f;
        float t = boxRect.top + 2.0f;
        BPoint checkPoly[] = {
            BPoint(l + 0.5f, t + 4.5f),
            BPoint(l + 3.2f, t + 7.5f),
            BPoint(l + 7.8f, t + 1.5f),
            BPoint(l + 6.5f, t + 0.3f),
            BPoint(l + 3.2f, t + 5.0f),
            BPoint(l + 1.7f, t + 3.3f)
        };
        if (field->IsDangerous())
            parent->SetHighColor(215, 55, 55);
        else
            parent->SetHighColor(50, 185, 80);
        parent->FillPolygon(checkPoly, 6);
    }

    BRect textRect = rect;
    textRect.left = boxRect.right + 6.0f;

    if (!field->IsGroup()) {
        if (field->IsDangerous()) parent->SetHighColor(215, 55, 55);
        else parent->SetHighColor(50, 185, 80);
    }
    BStringColumn::DrawField(field, textRect, parent);
    parent->SetHighColor(oldHigh);
}

RuleRow::RuleRow(const char* groupTitle)
    : BRow(),
      fRule(nullptr)
{
    SetField(new CheckField(groupTitle, false, true, false), 0);
    SetField(new BStringField(""), 1);
    SetField(new BStringField(""), 2);
    SetField(new BStringField(""), 3);
}

RuleRow::RuleRow(CleanRule* rule)
    : BRow(),
      fRule(rule)
{
    BString label;
    if (rule->dangerous) label << "[!] " << rule->name;
    else label = rule->name;

    SetField(new CheckField(label.String(), rule->checked, false, rule->dangerous), 0);
    SetField(new BStringField("0"), 1);
    SetField(new BStringField("0"), 2);
    SetField(new BStringField("0 bytes"), 3);
    UpdateStats();
}

BString RuleRow::GetGroupName() const {
    return BString(static_cast<const CheckField*>(GetField(0))->String());
}

bool RuleRow::IsGroupChecked() const {
    return static_cast<const CheckField*>(GetField(0))->IsChecked();
}

void RuleRow::SetGroupChecked(bool checked) {
    static_cast<CheckField*>(GetField(0))->SetChecked(checked);
}

void RuleRow::UpdateStats() {
    if (!fRule) return;
    BString folders, files;
    folders.SetToFormat("%d", fRule->folderCount);
    files.SetToFormat("%d", fRule->fileCount);

    static_cast<CheckField*>(GetField(0))->SetChecked(fRule->checked);
    static_cast<BStringField*>(GetField(1))->SetString(folders.String());
    static_cast<BStringField*>(GetField(2))->SetString(files.String());
    static_cast<BStringField*>(GetField(3))->SetString(CleanerEngine::FormatSize(fRule->totalSize).String());
}

void RuleRow::ToggleCheck() {
    if (!fRule) return;
    fRule->checked = !fRule->checked;
    static_cast<CheckField*>(GetField(0))->SetChecked(fRule->checked);
}
