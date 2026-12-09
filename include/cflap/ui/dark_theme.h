#pragma once

#include <windows.h>

namespace cflap::ui {

inline constexpr char kPanToolActiveProperty[] = "CFLAP.PanToolActive";

void initializeDarkTheme();
void applyDarkTitleBar(HWND window);
HBRUSH colorDarkControl(HDC dc, UINT message);
void drawDarkButton(const DRAWITEMSTRUCT& item);
void shutdownDarkTheme();

} // namespace cflap::ui
