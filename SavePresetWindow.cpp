#include "Lang.h"
#include "SavePresetWindow.h"
#include <Button.h>
#include <LayoutBuilder.h>

enum {
    MSG_DO_SAVE = 'dosv'
};

SavePresetWindow::SavePresetWindow(BMessenger target)
    : BWindow(BRect(200, 200, 520, 310), TR("Save Preset", "Zapisz zestaw opcji"),
              B_MODAL_WINDOW, B_AUTO_UPDATE_SIZE_LIMITS | B_NOT_RESIZABLE),
      fTarget(target)
{
    fNameInput = new BTextControl("name", TR("Preset name:", "Nazwa zestawu:"), TR("My preset", "Mój zestaw"), NULL);
    BButton* btnCancel = new BButton("cancel", TR("Cancel", "Anuluj"), new BMessage(B_QUIT_REQUESTED));
    BButton* btnSave = new BButton("save", TR("Save", "Zapisz"), new BMessage(MSG_DO_SAVE));
    btnSave->MakeDefault(true);

    BLayoutBuilder::Group<>(this, B_VERTICAL, B_USE_DEFAULT_SPACING)
        .SetInsets(B_USE_WINDOW_INSETS)
        .Add(fNameInput)
        .AddGroup(B_HORIZONTAL)
            .AddGlue()
            .Add(btnCancel)
            .Add(btnSave)
        .End();

    fNameInput->MakeFocus(true);
}

void SavePresetWindow::MessageReceived(BMessage* message) {
    if (message->what == MSG_DO_SAVE) {
        BMessage reply(MSG_SAVE_PRESET_CONFIRMED);
        reply.AddString("preset_name", fNameInput->Text());
        fTarget.SendMessage(&reply);
        PostMessage(B_QUIT_REQUESTED);
        return;
    }
    BWindow::MessageReceived(message);
}
