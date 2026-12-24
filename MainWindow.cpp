#include <OS.h>
#include "Lang.h"
#include <AboutWindow.h>
#include "MainWindow.h"
#include "CleanerEngine.h"
#include "PresetManager.h"
#include "ToolIcons.h"
#include "SavePresetWindow.h"
#include <LayoutBuilder.h>
#include <MenuItem.h>
#include <Alert.h>
#include <Entry.h>
#include <Roster.h>
#include <map>

MainWindow::MainWindow()
    : BWindow(BRect(100, 100, 780, 580), "BeClean", B_TITLED_WINDOW,
              B_AUTO_UPDATE_SIZE_LIMITS | B_QUIT_ON_WINDOW_CLOSE)
{
    fRules = CleanerEngine::BuildDetectedRules();
    PresetManager::ApplyDefaultSafePreset(fRules);

    _BuildMenuBar();
    _BuildToolBar();

    fPresetsMenu = new BPopUpMenu("Default (Bezpieczne)");
    fPresetsField = new BMenuField("presets", "Presets:", fPresetsMenu);
    _RebuildPresetsMenu("Default (Bezpieczne)");

    fSummaryText = new BStringView("summary", TR("Scanning system...", "Skanowanie systemu..."));
    fBtnClean = new BButton("clean", "Clean up", new BMessage(MSG_CLEAN));

    fTreeView = new BColumnListView("tree", B_NAVIGABLE, B_FANCY_BORDER, false);
    fTreeView->AddColumn(new CheckColumn("Remove", 340, 200, 600, B_TRUNCATE_END), 0);
    fTreeView->AddColumn(new BStringColumn("Folders", 75, 50, 150, B_TRUNCATE_END, B_ALIGN_RIGHT), 1);
    fTreeView->AddColumn(new BStringColumn("Files", 75, 50, 150, B_TRUNCATE_END, B_ALIGN_RIGHT), 2);
    fTreeView->AddColumn(new BStringColumn("Size", 115, 80, 200, B_TRUNCATE_END, B_ALIGN_RIGHT), 3);
    fTreeView->SetExplicitMinSize(BSize(640, 340));

    fTreeView->SetSelectionMessage(new BMessage(MSG_ROW_CLICK));
    fTreeView->SetInvocationMessage(new BMessage(MSG_ROW_INVOKE));

    BLayoutBuilder::Group<>(this, B_VERTICAL, 0)
        .Add(fMenuBar)
        .Add(fToolBar)
        .AddGroup(B_VERTICAL, B_USE_DEFAULT_SPACING)
            .SetInsets(B_USE_WINDOW_INSETS)
            .Add(fTreeView, 1.0f)
            .Add(fSummaryText)
            .AddGroup(B_HORIZONTAL)
                .Add(fPresetsField)
                .AddGlue()
                .Add(fBtnClean)
            .End()
        .End();

    fScanning = false;
    fProgressWin = nullptr;
    fCancelClean = false;
    _BuildTree();
    _StartAsyncScan();
}

void MainWindow::_BuildMenuBar() {
    fMenuBar = new BMenuBar("menubar");

    BMenu* appMenu = new BMenu("BeClean");
    appMenu->AddItem(new BMenuItem(TR("About BeClean...", "O programie BeClean..."), new BMessage(MSG_ABOUT)));
    appMenu->AddSeparatorItem();
    appMenu->AddItem(new BMenuItem(TR("Quit", "Zakończ"), new BMessage(B_QUIT_REQUESTED), 'Q'));
    fMenuBar->AddItem(appMenu);

    BMenu* selMenu = new BMenu(TR("Selection", "Zaznaczenie"));
    selMenu->AddItem(new BMenuItem(TR("Select safe (Default)", "Zaznacz bezpieczne (Default)"), new BMessage(MSG_SEL_SAFE), 'D'));
    selMenu->AddItem(new BMenuItem(TR("Select all", "Zaznacz wszystko"), new BMessage(MSG_SEL_ALL), 'A'));
    selMenu->AddItem(new BMenuItem(TR("Select none", "Odznacz wszystko"), new BMessage(MSG_SEL_NONE), 'N'));
    selMenu->AddSeparatorItem();
    selMenu->AddItem(new BMenuItem(TR("Dry-Run preview (Log)", "Podgląd Dry-Run (Log)"), new BMessage(MSG_DRY_RUN), 'L'));
    selMenu->AddItem(new BMenuItem(TR("Rescan", "Skanuj ponownie"), new BMessage(MSG_SCAN), 'R'));
    fMenuBar->AddItem(selMenu);

    BMenu* presetMenu = new BMenu(TR("Presets", "Zestawy"));
    presetMenu->AddItem(new BMenuItem(TR("Save current preset as...", "Zapisz obecny zestaw jako..."), new BMessage(MSG_SAVE_PROMPT), 'S'));
    fMenuBar->AddItem(presetMenu);

    BMenu* viewMenu = new BMenu(TR("View", "Widok"));
    fLabelsItem = new BMenuItem(TR("Show icon labels", "Podpisy pod ikonami"), new BMessage(MSG_TOGGLE_LBL));
    fLabelsItem->SetMarked(true);
    viewMenu->AddItem(fLabelsItem);
    viewMenu->AddSeparatorItem();

    BMenu* langMenu = new BMenu(TR("Language / Język", "Język / Language"));
    BMenuItem* mAuto = new BMenuItem(TR("Auto (System)", "Auto (Systemowy)"), new BMessage(MSG_LANG_AUTO));
    BMenuItem* mEn   = new BMenuItem("English", new BMessage(MSG_LANG_EN));
    BMenuItem* mPl   = new BMenuItem("Polski", new BMessage(MSG_LANG_PL));
    AppLanguage cur = Lang::GetLanguageSetting();
    mAuto->SetMarked(cur == LANG_AUTO);
    mEn->SetMarked(cur == LANG_EN);
    mPl->SetMarked(cur == LANG_PL);
    langMenu->AddItem(mAuto);
    langMenu->AddItem(mEn);
    langMenu->AddItem(mPl);
    viewMenu->AddItem(langMenu);

    fMenuBar->AddItem(viewMenu);
}

void MainWindow::_BuildToolBar() {
    fToolBar = new IconBar();
    fToolBar->AddAction(MSG_SEL_SAFE, this, ToolIcons::CreateIcon(ICON_SELECT_SAFE), TR("Select safe (Default)", "Zaznacz bezpieczne (Default)"), TR("Safe", "Bezpieczne"));
    fToolBar->AddAction(MSG_SEL_ALL, this, ToolIcons::CreateIcon(ICON_SELECT_ALL), TR("Select all", "Zaznacz wszystko"), TR("All", "Wszystkie"));
    fToolBar->AddAction(MSG_SEL_NONE, this, ToolIcons::CreateIcon(ICON_SELECT_NONE), TR("Select none", "Odznacz wszystko"), TR("None", "Odznacz"));
    fToolBar->AddSeparator();
    fToolBar->AddAction(MSG_SAVE_PROMPT, this, ToolIcons::CreateIcon(ICON_SAVE_PRESET), TR("Save preset", "Zapisz zestaw opcji"), TR("Save preset", "Zapisz zestaw"));
    fToolBar->AddAction(MSG_DRY_RUN, this, ToolIcons::CreateIcon(ICON_DRY_RUN), TR("Dry-Run preview (Log)", "Podgląd Dry-Run (Log)"), "Dry-Run");
    fToolBar->AddSeparator();
    fToolBar->AddAction(MSG_SCAN, this, ToolIcons::CreateIcon(ICON_RESCAN), TR("Rescan", "Skanuj ponownie"), TR("Rescan", "Skanuj"));
    fToolBar->FinishLayout();
}

void MainWindow::_RebuildPresetsMenu(const char* selectName) {
    while (fPresetsMenu->CountItems() > 0)
        delete fPresetsMenu->RemoveItem((int32)0);

    BMessage* defMsg = new BMessage(MSG_LOAD_PRESET);
    defMsg->AddString("preset_name", "Default (Bezpieczne)");
    BMenuItem* defItem = new BMenuItem("Default (Bezpieczne)", defMsg);
    fPresetsMenu->AddItem(defItem);
    if (!selectName || strcmp(selectName, "Default (Bezpieczne)") == 0)
        defItem->SetMarked(true);

    std::vector<BString> custom = PresetManager::ListCustomPresets();
    if (!custom.empty()) fPresetsMenu->AddSeparatorItem();

    for (const auto& name : custom) {
        BMessage* msg = new BMessage(MSG_LOAD_PRESET);
        msg->AddString("preset_name", name.String());
        BMenuItem* item = new BMenuItem(name.String(), msg);
        fPresetsMenu->AddItem(item);
        if (selectName && name == selectName) item->SetMarked(true);
    }
}

void MainWindow::_BuildTree() {
    fTreeView->Clear();
    fRuleRows.clear();
    fGroupRows.clear();

    std::map<BString, RuleRow*> groupRows;
    for (auto& rule : fRules) {
        RuleRow* parentRow = nullptr;
        auto it = groupRows.find(rule.group);
        if (it == groupRows.end()) {
            parentRow = new RuleRow(rule.group.String());
            fTreeView->AddRow(parentRow);
            fTreeView->ExpandOrCollapse(parentRow, true);
            groupRows[rule.group] = parentRow;
            fGroupRows.push_back(parentRow);
        } else {
            parentRow = it->second;
        }
        RuleRow* itemRow = new RuleRow(&rule);
        fTreeView->AddRow(itemRow, parentRow);
        fRuleRows.push_back(itemRow);
    }
}

int32 MainWindow::_ScanThreadFunc(void* data) {
    MainWindow* win = static_cast<MainWindow*>(data);
    CleanerEngine::ScanRules(win->fScannedRules);
    BMessenger(win).SendMessage(MSG_SCAN_DONE);
    return 0;
}

void MainWindow::_StartAsyncScan() {
    if (fScanning) return;
    fScanning = true;
    fBtnClean->SetEnabled(false);
    fSummaryText->SetText(TR("Scanning system in background...", "Skanowanie systemu w tle..."));

    fScannedRules = fRules;
    thread_id tid = spawn_thread(_ScanThreadFunc, "beclean_scanner", B_NORMAL_PRIORITY, this);
    if (tid >= 0) {
        resume_thread(tid);
    } else {
        CleanerEngine::ScanRules(fScannedRules);
        _FinishAsyncScan();
    }
}

void MainWindow::_FinishAsyncScan() {
    for (size_t i = 0; i < fRules.size() && i < fScannedRules.size(); ++i) {
        bool keepChecked = fRules[i].checked;
        fRules[i] = fScannedRules[i];
        fRules[i].checked = keepChecked;
    }
    for (auto* row : fRuleRows) {
        row->UpdateStats();
        fTreeView->InvalidateRow(row);
    }
    fScanning = false;
    _SyncGroupCheckboxes();
    _UpdateSummary();
}

void MainWindow::_UpdateSummary() {
    off_t selectedBytes = 0;
    int32 selectedItems = 0;
    for (const auto& r : fRules) {
        if (r.checked) { selectedBytes += r.totalSize; selectedItems += r.fileCount; }
    }
    BString text;
    text.SetToFormat(TR("Selected: %d files | To free: %s (2x click = open Dry-Run log)", "Zaznaczone: %d plików | Do zwolnienia: %s (2x klik = otwórz log Dry-Run)"),
        selectedItems, CleanerEngine::FormatSize(selectedBytes).String());
    fSummaryText->SetText(text.String());
    fBtnClean->SetEnabled(selectedBytes > 0);
}

void MainWindow::_ShowDryRunDetails(CleanRule* singleRule) {
    const char* logPath = "/tmp/BeClean_dryrun.log";
    if (!CleanerEngine::WriteDryRunLog(fRules, singleRule, logPath)) return;
    entry_ref ref;
    if (get_ref_for_path(logPath, &ref) == B_OK) be_roster->Launch(&ref);
}


void MainWindow::_SyncGroupCheckboxes() {
    for (auto* gRow : fGroupRows) {
        BString gName = gRow->GetGroupName();
        bool anySafeChecked = false;
        for (const auto& r : fRules) {
            if (r.group == gName && !r.dangerous && r.checked) {
                anySafeChecked = true;
                break;
            }
        }
        gRow->SetGroupChecked(anySafeChecked);
        fTreeView->InvalidateRow(gRow);
    }
}

int32 MainWindow::_CleanThreadFunc(void* data) {
    MainWindow* win = static_cast<MainWindow*>(data);
    BMessenger progMessenger(win->fProgressWin);
    off_t freed = CleanerEngine::CleanSelected(win->fRules, &progMessenger, &win->fCancelClean);

    BMessage doneMsg(MSG_CLEAN_DONE);
    doneMsg.AddInt64("freed", freed);
    BMessenger(win).SendMessage(&doneMsg);
    return 0;
}

void MainWindow::_StartAsyncClean() {
    off_t total = 0;
    int32 totalFiles = 0;
    bool hasDangerous = false;
    for (const auto& r : fRules) {
        if (r.checked && r.totalSize > 0) {
            total += r.totalSize;
            totalFiles += r.fileCount;
            if (r.dangerous) hasDangerous = true;
        }
    }
    if (total == 0) return;

    BString msg;
    msg.SetToFormat(TR("Are you sure you want to permanently delete selected items (%s)?", "Czy na pewno trwale usunąć zaznaczone elementy (%s)?"), CleanerEngine::FormatSize(total).String());
    if (hasDangerous)
        msg << TR("\n\nWARNING: Sensitive data selected (Passwords / Cookies / History / Forms / Bash history)!", "\n\nUWAGA: Zaznaczono wrażliwe dane (Hasła / Cookies / Historia / Formularze / Bash history)!");

    BAlert* alert = new BAlert("BeClean", msg.String(), TR("Cancel", "Anuluj"), "Clean up", NULL, B_WIDTH_AS_USUAL, B_WARNING_ALERT);
    if (alert->Go() != 1) return;

    fBtnClean->SetEnabled(false);
    fCancelClean = false;
    fProgressWin = new ProgressWindow(totalFiles);
    fProgressWin->CenterIn(Frame());
    fProgressWin->Show();

    thread_id tid = spawn_thread(_CleanThreadFunc, "beclean_cleaner", B_LOW_PRIORITY, this);
    if (tid >= 0) {
        resume_thread(tid);
    } else {
        off_t freed = CleanerEngine::CleanSelected(fRules);
        _FinishAsyncClean(freed);
    }
}

void MainWindow::_FinishAsyncClean(off_t freedBytes) {
    if (fProgressWin) {
        if (fProgressWin->IsCancelled()) fCancelClean = true;
        fProgressWin->PostMessage(B_QUIT_REQUESTED);
        fProgressWin = nullptr;
    }
    _StartAsyncScan();
    BString done;
    done.SetToFormat(TR("Successfully cleaned: %s!", "Wyczyszczono pomyślnie: %s!"), CleanerEngine::FormatSize(freedBytes).String());
    fSummaryText->SetText(done.String());
}

void MainWindow::_RetranslateUI() {
    // 1. Zachowujemy obecne zaznaczenia (checked) reguł
    std::map<RuleId, bool> savedChecks;
    for (const auto& r : fRules) savedChecks[r.id] = r.checked;

    // 2. Przebudowujemy reguły w nowym języku i przywracamy stan zaznaczeń + statystyki
    fRules = CleanerEngine::BuildDetectedRules();
    for (auto& r : fRules) {
        if (savedChecks.count(r.id)) r.checked = savedChecks[r.id];
    }

    // 3. Przebudowujemy pasek menu i pasek narzędziowy w miejscu
    BGroupLayout* rootLayout = dynamic_cast<BGroupLayout*>(GetLayout());
    if (rootLayout) {
        BMenuBar* oldMenu = fMenuBar;
        IconBar* oldBar = fToolBar;
        bool labelsShown = fLabelsItem ? fLabelsItem->IsMarked() : true;

        _BuildMenuBar();
        _BuildToolBar();
        if (fLabelsItem) fLabelsItem->SetMarked(labelsShown);
        fToolBar->SetShowLabels(labelsShown);

        rootLayout->RemoveView(oldMenu);
        rootLayout->RemoveView(oldBar);
        delete oldMenu;
        delete oldBar;

        rootLayout->AddView(0, fMenuBar);
        rootLayout->AddView(1, fToolBar);
    }

    fPresetsField->SetLabel(TR("Presets:", "Zestawy:"));
    fScanning = false;
    fProgressWin = nullptr;
    fCancelClean = false;
    _BuildTree();
    _StartAsyncScan();
}

void MainWindow::MessageReceived(BMessage* message) {
    switch (message->what) {
        case MSG_SCAN:
        case ICON_RESCAN: _StartAsyncScan(); break;
        case MSG_SCAN_DONE: _FinishAsyncScan(); break;
        case MSG_CLEAN: _StartAsyncClean(); break;
        case MSG_CLEAN_DONE: { off_t f = 0; message->FindInt64("freed", &f); _FinishAsyncClean(f); break; }
        case MSG_DRY_RUN: _ShowDryRunDetails(nullptr); break;
        case MSG_TOGGLE_LBL: {
            bool show = !fLabelsItem->IsMarked();
            fLabelsItem->SetMarked(show);
            fToolBar->SetShowLabels(show);
            break;
        }
        case MSG_LANG_AUTO:
        case MSG_LANG_EN:
        case MSG_LANG_PL: {
            AppLanguage nl = (message->what == MSG_LANG_PL) ? LANG_PL : (message->what == MSG_LANG_EN ? LANG_EN : LANG_AUTO);
            Lang::SetLanguage(nl);
            _RetranslateUI();
            break;
        }
        case MSG_ABOUT: {
            BAboutWindow* about = new BAboutWindow("BeClean", "application/x-vnd.BeClean");
            about->AddDescription(TR("Native system cleaning, optimization and diagnostics utility for Haiku.", "Natywne narzędzie do czyszczenia, optymalizacji i diagnostyki systemu Haiku."));
            about->AddCopyright(2026, "Projekt BeClean dla Haiku OS");
            const char* authors[] = {
                "Twórca pomysłu i projektu BeClean",
                NULL
            };
            about->AddAuthors(authors);
            about->AddExtraInfo(TR("Version 1.4.8 — includes Dry-Run log preview, custom presets and browser support (Firefox, LibreWolf, WebPositive, Falkon, QupZilla, Otter, NetSurf).", "Wersja 1.4.8 — zawiera tryb podglądu Dry-Run, zarządzanie zestawami opcji oraz obsługę przeglądarek Firefox, LibreWolf, WebPositive, Falkon, QupZilla, Otter i NetSurf."));
            about->CenterIn(Frame());
            about->Show();
            break;
        }
        case MSG_SEL_SAFE:
            PresetManager::ApplyDefaultSafePreset(fRules);
            for (auto* row : fRuleRows) { row->UpdateStats(); fTreeView->InvalidateRow(row); }
            _RebuildPresetsMenu("Default (Bezpieczne)");
            _SyncGroupCheckboxes();
            _UpdateSummary(); break;
        case MSG_SEL_ALL:
            for (auto* row : fRuleRows) {
                if (row->GetRule()) { row->GetRule()->checked = true; row->UpdateStats(); fTreeView->InvalidateRow(row); }
            }
            _UpdateSummary(); break;
        case MSG_SEL_NONE:
            for (auto* row : fRuleRows) {
                if (row->GetRule()) { row->GetRule()->checked = false; row->UpdateStats(); fTreeView->InvalidateRow(row); }
            }
            _UpdateSummary(); break;
        case MSG_SAVE_PROMPT: {
            SavePresetWindow* w = new SavePresetWindow(BMessenger(this));
            w->Show(); break;
        }
        case MSG_SAVE_PRESET_CONFIRMED: {
            BString name;
            if (message->FindString("preset_name", &name) == B_OK && name.Length() > 0) {
                PresetManager::SavePreset(name.String(), fRules);
                _RebuildPresetsMenu(name.String());
            }
            break;
        }
        case MSG_LOAD_PRESET: {
            BString name;
            if (message->FindString("preset_name", &name) == B_OK) {
                PresetManager::LoadPreset(name.String(), fRules);
                for (auto* row : fRuleRows) { row->UpdateStats(); fTreeView->InvalidateRow(row); }
                _UpdateSummary();
            }
            break;
        }
        case MSG_ROW_CLICK: {
            RuleRow* row = dynamic_cast<RuleRow*>(fTreeView->CurrentSelection());
            if (!row) break;
            if (row->IsGroupHeader()) {
                bool newState = !row->IsGroupChecked();
                row->SetGroupChecked(newState);
                fTreeView->InvalidateRow(row);
                BString gName = row->GetGroupName();
                for (auto* rRow : fRuleRows) {
                    CleanRule* r = rRow->GetRule();
                    if (r && r->group == gName) {
                        r->checked = newState ? !r->dangerous : false;
                        rRow->UpdateStats();
                        fTreeView->InvalidateRow(rRow);
                    }
                }
                _UpdateSummary();
            } else {
                row->ToggleCheck();
                fTreeView->InvalidateRow(row);
                _SyncGroupCheckboxes();
                _UpdateSummary();
            }
            break;
        }
        case MSG_ROW_INVOKE: {
            RuleRow* row = dynamic_cast<RuleRow*>(fTreeView->CurrentSelection());
            if (row && !row->IsGroupHeader()) _ShowDryRunDetails(row->GetRule());
            break;
        }
        default: BWindow::MessageReceived(message); break;
    }
}
