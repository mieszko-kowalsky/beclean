#include <SpaceLayoutItem.h>
#include "IconBar.h"
#include <SeparatorView.h>

IconButton::IconButton(const char* name, BBitmap* icon, const char* label, BMessage* message)
    : BControl(name, label, message, B_WILL_DRAW),
      fIcon(icon),
      fText(label),
      fHover(false),
      fPressed(false),
      fShowLabel(true)
{
    SetViewUIColor(B_PANEL_BACKGROUND_COLOR);
}

IconButton::~IconButton() { delete fIcon; }

void IconButton::SetShowLabel(bool show) {
    fShowLabel = show;
    InvalidateLayout();
    Invalidate();
}

BSize IconButton::MinSize() {
    float w = 44.0f;
    if (fShowLabel && fText.Length() > 0) {
        float tw = StringWidth(fText.String()) + 12.0f;
        if (tw > w) w = tw;
    }
    float h = fShowLabel ? 54.0f : 40.0f;
    return BSize(w, h);
}

BSize IconButton::PreferredSize() { return MinSize(); }

void IconButton::Draw(BRect) {
    BRect b = Bounds();
    SetHighColor(ui_color(B_PANEL_BACKGROUND_COLOR));
    FillRect(b);

    if (fHover || fPressed) {
        rgb_color tint = tint_color(ui_color(B_PANEL_BACKGROUND_COLOR),
                                    fPressed ? B_DARKEN_2_TINT : B_DARKEN_1_TINT);
        SetHighColor(tint);
        FillRoundRect(b.InsetByCopy(1, 1), 4, 4);
        SetHighColor(ui_color(B_CONTROL_BORDER_COLOR));
        StrokeRoundRect(b.InsetByCopy(1, 1), 4, 4);
    }

    if (fIcon) {
        float ix = (b.Width() - fIcon->Bounds().Width()) / 2.0f;
        float iy = fShowLabel ? 4.0f : (b.Height() - fIcon->Bounds().Height()) / 2.0f;
        SetDrawingMode(B_OP_ALPHA);
        SetBlendingMode(B_PIXEL_ALPHA, B_ALPHA_COMPOSITE);
        DrawBitmap(fIcon, BPoint(ix, iy));
        SetDrawingMode(B_OP_COPY);
    }

    if (fShowLabel && fText.Length() > 0) {
        BFont font(be_plain_font);
        font.SetSize(be_plain_font->Size() * 0.85f);
        SetFont(&font);
        SetHighColor(ui_color(B_PANEL_TEXT_COLOR));
        float tw = StringWidth(fText.String());
        DrawString(fText.String(), BPoint((b.Width() - tw) / 2.0f, b.bottom - 5.0f));
    }
}

void IconButton::MouseMoved(BPoint, uint32 code, const BMessage*) {
    bool inside = (code == B_ENTERED_VIEW || code == B_INSIDE_VIEW);
    if (fHover != inside) { fHover = inside; Invalidate(); }
}

void IconButton::MouseDown(BPoint) {
    fPressed = true; SetMouseEventMask(B_POINTER_EVENTS); Invalidate();
}

void IconButton::MouseUp(BPoint where) {
    if (fPressed) {
        fPressed = false; Invalidate();
        if (Bounds().Contains(where)) Invoke();
    }
}

IconBar::IconBar() : BView("iconbar", B_WILL_DRAW) {
    SetViewUIColor(B_PANEL_BACKGROUND_COLOR);
    fLayout = new BGroupLayout(B_HORIZONTAL, 2.0f);
    fLayout->SetInsets(4, 2, 4, 2);
    SetLayout(fLayout);
}

void IconBar::AddAction(uint32 what, BHandler* target, BBitmap* icon, const char* tooltip, const char* label) {
    IconButton* btn = new IconButton(label, icon, label, new BMessage(what));
    btn->SetTarget(target);
    btn->SetToolTip(tooltip);
    fLayout->AddView(btn);
}

void IconBar::AddSeparator() {
    fLayout->AddView(new BSeparatorView(B_VERTICAL, B_PLAIN_BORDER));
}

void IconBar::FinishLayout() { fLayout->AddItem(BSpaceLayoutItem::CreateGlue()); }

void IconBar::SetShowLabels(bool show) {
    for (int32 i = 0; i < CountChildren(); ++i) {
        IconButton* btn = dynamic_cast<IconButton*>(ChildAt(i));
        if (btn) btn->SetShowLabel(show);
    }
}
