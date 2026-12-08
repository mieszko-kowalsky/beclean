#ifndef TOOLICONS_H
#define TOOLICONS_H

#include <Bitmap.h>

enum ToolIconType {
    ICON_SELECT_SAFE = 0,
    ICON_SELECT_ALL,
    ICON_SELECT_NONE,
    ICON_SAVE_PRESET,
    ICON_DRY_RUN,
    ICON_RESCAN
};

class ToolIcons {
public:
    static BBitmap* CreateIcon(ToolIconType type);
};

#endif
