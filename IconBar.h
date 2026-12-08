#ifndef ICONBAR_H
#define ICONBAR_H

#include <View.h>
#include <Control.h>
#include <Bitmap.h>
#include <String.h>
#include <GroupLayout.h>

class IconButton : public BControl {
public:
    IconButton(const char* name, BBitmap* icon, const char* label, BMessage* message);
    ~IconButton();

    void Draw(BRect updateRect) override;
    void MouseMoved(BPoint where, uint32 code, const BMessage* dragMessage) override;
    void MouseDown(BPoint where) override;
    void MouseUp(BPoint where) override;
    BSize MinSize() override;
    BSize PreferredSize() override;
    void SetShowLabel(bool show);

private:
    BBitmap* fIcon;
    BString fText;
    bool fHover;
    bool fPressed;
    bool fShowLabel;
};

class IconBar : public BView {
public:
    IconBar();
    void AddAction(uint32 what, BHandler* target, BBitmap* icon, const char* tooltip, const char* label);
    void AddSeparator();
    void FinishLayout();
    void SetShowLabels(bool show);

private:
    BGroupLayout* fLayout;
};

#endif
