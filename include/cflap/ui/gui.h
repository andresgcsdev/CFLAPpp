#pragma once

#include <windows.h>

namespace cflap::ui {

/// Creates the native Win32 window and runs its message loop.
int runGui(HINSTANCE instance, int showCommand);

} // namespace cflap::ui
