NAME = BeClean
TYPE = APP
SRCS = main.cpp MainWindow.cpp CleanerEngine.cpp CheckableRow.cpp PresetManager.cpp ToolIcons.cpp SavePresetWindow.cpp IconBar.cpp Lang.cpp ProgressWindow.cpp
LIBS = be columnlistview shared stdc++
RDEFS = BeClean.rdef
SYSTEM_INCLUDE_PATHS = /boot/system/develop/headers/private/interface /boot/system/develop/headers/private/shared
WARNINGS = ALL
OPTIMIZE = FULL

include $(BUILDHOME)/etc/makefile-engine
