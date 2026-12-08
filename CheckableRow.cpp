#include "CheckableRow.h"
#include "CleanerEngine.h"
#include <View.h>

CheckField::CheckField(const char* string, bool checked, bool isGroup)
    : BStringField(string),
      fChecked(checked),
      fIsGroup(isGroup)
{
}

CheckColumn::CheckColumn(const char* title, float width, float minWidth, float maxWidth, uint32 truncate)
    : BStringColumn(title, width, minWidth, maxWidth, truncate)
{
}

void CheckColumn::DrawField(BField* _field, BRect rect, BView* parent) {
    CheckField* field = dynamic_cast<CheckField*>(_field);
    if (!field) {
        BStringColumn::DrawField(_field, rect, parent);
        return;
    }

    if (field->IsGroup()) {
        BFont boldFont(be_bold_font);
        parent->SetFont(&boldFont);
        BStringColumn::DrawField(field, rect, parent);
        parent->SetFont(be_plain_font);
        return;
    }

    // Rysujemy kwadracik checkboxa po lewej stronie w wierszu
    float boxSize = 12.0f;
    float top = rect.top + (rect.Height() - boxSize) / 2.0f;
    BRect boxRect(rect.left + 4.0f, top, rect.left + 4.0f + boxSize, top + boxSize);

    rgb_color oldHigh = parent->HighColor();
    parent->SetHighColor(ui_color(B_CONTROL_BORDER_COLOR));
    parent->StrokeRect(boxRect);

    if (field->IsChecked()) {
        BRect inner = boxRect.InsetByCopy(2.0f, 2.0f);
        parent->SetHighColor(ui_color(B_CONTROL_MARK_COLOR));
        parent->SetPenSize(2.0f);
        parent->StrokeLine(BPoint(inner.left, inner.top + inner.Height() * 0.5f),
                           BPoint(inner.left + inner.Width() * 0.4f, inner.bottom));
        parent->StrokeLine(BPoint(inner.left + inner.Width() * 0.4f, inner.bottom),
                           BPoint(inner.right, inner.top));
        parent->SetPenSize(1.0f);
    }
    parent->SetHighColor(oldHigh);

    // Przesuwamy tekst obok checkboxa
    BRect textRect = rect;
    textRect.left = boxRect.right + 6.0f;
    BStringColumn::DrawField(field, textRect, parent);
}

RuleRow::RuleRow(const char* groupTitle)
    : BRow(),
      fRule(nullptr)
{
    SetField(new CheckField(groupTitle, false, true), 0);
    SetField(new BStringField(""), 1);
    SetField(new BStringField(""), 2);
    SetField(new BStringField(""), 3);
}

RuleRow::RuleRow(CleanRule* rule)
    : BRow(),
      fRule(rule)
{
    SetField(new CheckField(rule->name.String(), rule->checked, false), 0);
    SetField(new BStringField("0"), 1);
    SetField(new BStringField("0"), 2);
    SetField(new BStringField("0 bytes"), 3);
    UpdateStats();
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
