#include "ProgressWindow.h"
#include "Lang.h"
#include <LayoutBuilder.h>

ProgressWindow::ProgressWindow(int32 totalFiles)
    : BWindow(BRect(0, 0, 460, 115), TR("Cleaning in progress...", "Trwa czyszczenie..."),
              B_FLOATING_WINDOW, B_NOT_RESIZABLE | B_NOT_CLOSABLE),
      fCancelled(false)
{
    fBar = new BStatusBar("progress", TR("Removing files: ", "Usuwanie plików: "));
    fBar->SetMaxValue(totalFiles > 0 ? (float)totalFiles : 1.0f);

    fItemLabel = new BStringView("current", TR("Preparing...", "Przygotowywanie..."));
    fItemLabel->SetTruncation(B_TRUNCATE_MIDDLE);
    fItemLabel->SetExplicitMinSize(BSize(430, B_SIZE_UNSET));
    fItemLabel->SetExplicitMaxSize(BSize(430, B_SIZE_UNSET));

    fCancelBtn = new BButton("cancel", TR("Cancel", "Anuluj"), new BMessage(MSG_CLEAN_CANCEL));

    BLayoutBuilder::Group<>(this, B_VERTICAL, B_USE_DEFAULT_SPACING)
        .SetInsets(B_USE_WINDOW_INSETS)
        .Add(fBar)
        .Add(fItemLabel)
        .AddGroup(B_HORIZONTAL)
            .AddGlue()
            .Add(fCancelBtn)
        .End();
}

void ProgressWindow::MessageReceived(BMessage* message) {
    switch (message->what) {
        case MSG_CLEAN_PROGRESS: {
            int32 delta = 0;
            BString current;
            if (message->FindInt32("delta", &delta) == B_OK && delta > 0) {
                BString trailing;
                trailing.SetToFormat("%d / %d", (int)(fBar->CurrentValue() + delta), (int)fBar->MaxValue());
                fBar->Update((float)delta, NULL, trailing.String());
            }
            if (message->FindString("current", &current) == B_OK) {
                fItemLabel->SetText(current.String());
            }
            break;
        }
        case MSG_CLEAN_CANCEL:
            fCancelled = true;
            fCancelBtn->SetEnabled(false);
            fItemLabel->SetText(TR("Cancelling...", "Anulowanie..."));
            break;
        default:
            BWindow::MessageReceived(message);
            break;
    }
}
