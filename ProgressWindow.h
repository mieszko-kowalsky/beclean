#ifndef PROGRESSWINDOW_H
#define PROGRESSWINDOW_H

#include <Window.h>
#include <StatusBar.h>
#include <StringView.h>
#include <Button.h>

enum {
    MSG_CLEAN_PROGRESS = 'cprg',
    MSG_CLEAN_FINISHED = 'cfns',
    MSG_CLEAN_CANCEL   = 'ccnl'
};

class ProgressWindow : public BWindow {
public:
    ProgressWindow(int32 totalFiles);
    void MessageReceived(BMessage* message) override;
    bool IsCancelled() const { return fCancelled; }

private:
    BStatusBar* fBar;
    BStringView* fItemLabel;
    BButton* fCancelBtn;
    bool fCancelled;
};

#endif
