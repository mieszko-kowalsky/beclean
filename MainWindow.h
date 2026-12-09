#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <Window.h>
#include <Button.h>
#include <MenuBar.h>
#include <MenuField.h>
#include <PopUpMenu.h>
#include <StringView.h>
#include <ColumnListView.h>
#include "IconBar.h"
#include "CleanerTypes.h"
#include "CheckableRow.h"
#include <vector>

enum {
    MSG_SCAN        = 'scan',
    MSG_SCAN_DONE   = 'scdn',
    MSG_CLEAN       = 'clen',
    MSG_DRY_RUN     = 'dryr',
    MSG_SEL_SAFE    = 'sels',
    MSG_SEL_ALL     = 'sela',
    MSG_SEL_NONE    = 'seln',
    MSG_SAVE_PROMPT = 'svpr',
    MSG_LOAD_PRESET = 'ldpr',
    MSG_ABOUT       = 'abot',
    MSG_TOGGLE_LBL  = 'tlbl',
    MSG_LANG_AUTO   = 'lnau',
    MSG_LANG_EN     = 'lnen',
    MSG_LANG_PL     = 'lnpl',
    MSG_ROW_CLICK   = 'rclk',
    MSG_ROW_INVOKE  = 'rinv'
};

class MainWindow : public BWindow {
public:
    MainWindow();
    void MessageReceived(BMessage* message) override;

private:
    void _BuildMenuBar();
    void _RetranslateUI();
    void _BuildToolBar();
    void _BuildTree();
    void _RebuildPresetsMenu(const char* selectName = nullptr);
    void _StartAsyncScan();
    void _FinishAsyncScan();
    static int32 _ScanThreadFunc(void* data);
    void _UpdateSummary();
    void _ShowDryRunDetails(CleanRule* singleRule = nullptr);
    void _CleanSelected();

    BMenuBar* fMenuBar;
    BMenuItem* fLabelsItem;
    IconBar* fToolBar;
    BColumnListView* fTreeView;
    BPopUpMenu* fPresetsMenu;
    BMenuField* fPresetsField;
    BButton* fBtnClean;
    BStringView* fSummaryText;

    std::vector<CleanRule> fRules;
    std::vector<CleanRule> fScannedRules;
    bool fScanning;
    std::vector<RuleRow*> fRuleRows;
};

#endif
