#include <Application.h>
#include "MainWindow.h"
#include "Lang.h"

class BeCleanApp : public BApplication {
public:
    BeCleanApp() : BApplication("application/x-vnd.BeClean") {}

    void ReadyToRun() override {
        Lang::Init();
        MainWindow* window = new MainWindow();
        window->Show();
    }
};

int main() {
    BeCleanApp app;
    app.Run();
    return 0;
}
