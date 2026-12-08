#ifndef SAVEPRESETWINDOW_H
#define SAVEPRESETWINDOW_H

#include <Window.h>
#include <TextControl.h>
#include <Messenger.h>

enum {
    MSG_SAVE_PRESET_CONFIRMED = 'svpc'
};

class SavePresetWindow : public BWindow {
public:
    SavePresetWindow(BMessenger target);
    void MessageReceived(BMessage* message) override;

private:
    BMessenger fTarget;
    BTextControl* fNameInput;
};

#endif
