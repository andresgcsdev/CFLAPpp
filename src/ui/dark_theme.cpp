#include "cflap/ui/dark_theme.h"

#include "cflap/ui/theme_colors.h"

#include <dwmapi.h>

#include <string>

#ifndef DWMWA_USE_IMMERSIVE_DARK_MODE
#define DWMWA_USE_IMMERSIVE_DARK_MODE 20
#endif

namespace cflap::ui {
namespace {

HBRUSH g_panelBrush = nullptr;
HBRUSH g_fieldBrush = nullptr;
HBRUSH g_buttonBrush = nullptr;
HBRUSH g_hoverBrush = nullptr;
HBRUSH g_pressedBrush = nullptr;
HBRUSH g_borderBrush = nullptr;

} // namespace

void initializeDarkTheme() {
    g_panelBrush = CreateSolidBrush(colors::panel);
    g_fieldBrush = CreateSolidBrush(colors::field);
    g_buttonBrush = CreateSolidBrush(colors::button);
    g_hoverBrush = CreateSolidBrush(colors::buttonHover);
    g_pressedBrush = CreateSolidBrush(colors::buttonPressed);
    g_borderBrush = CreateSolidBrush(colors::border);
}

void applyDarkTitleBar(HWND window) {
    const BOOL enabled = TRUE;
    const HRESULT currentAttribute =
        DwmSetWindowAttribute(window, DWMWA_USE_IMMERSIVE_DARK_MODE,
                              &enabled, sizeof(enabled));
    if (FAILED(currentAttribute)) {
        DwmSetWindowAttribute(window, 19, &enabled, sizeof(enabled));
    }
}

HBRUSH colorDarkControl(HDC dc, UINT message) {
    switch (message) {
    case WM_CTLCOLOREDIT:
    case WM_CTLCOLORLISTBOX:
        SetTextColor(dc, colors::text);
        SetBkColor(dc, colors::field);
        SetBkMode(dc, OPAQUE);
        return g_fieldBrush;
    case WM_CTLCOLORSCROLLBAR:
        SetBkColor(dc, colors::field);
        return g_fieldBrush;
    case WM_CTLCOLORSTATIC:
        SetTextColor(dc, colors::mutedText);
        SetBkColor(dc, colors::panel);
        SetBkMode(dc, TRANSPARENT);
        return g_panelBrush;
    default:
        SetTextColor(dc, colors::text);
        SetBkColor(dc, colors::panel);
        return g_panelBrush;
    }
}

void drawDarkButton(const DRAWITEMSTRUCT& item) {
    HBRUSH fill = g_buttonBrush;
    const bool panActive =
        GetPropA(item.hwndItem, kPanToolActiveProperty) != nullptr;
    if (panActive || (item.itemState & ODS_SELECTED) != 0) {
        fill = g_pressedBrush;
    } else if ((item.itemState & ODS_HOTLIGHT) != 0) {
        fill = g_hoverBrush;
    }
    FillRect(item.hDC, &item.rcItem, fill);
    FrameRect(item.hDC, &item.rcItem, g_borderBrush);

    char text[128]{};
    GetWindowTextA(item.hwndItem, text, static_cast<int>(sizeof(text)));
    SetBkMode(item.hDC, TRANSPARENT);
    SetTextColor(item.hDC,
                 (item.itemState & ODS_DISABLED) != 0
                     ? colors::mutedText
                     : colors::text);
    RECT textRect = item.rcItem;
    InflateRect(&textRect, -5, -2);
    DrawTextA(item.hDC, text, -1, &textRect,
              DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);

    if ((item.itemState & ODS_FOCUS) != 0) {
        RECT focusRect = item.rcItem;
        InflateRect(&focusRect, -4, -4);
        DrawFocusRect(item.hDC, &focusRect);
    }
}

void shutdownDarkTheme() {
    for (HBRUSH brush : {g_panelBrush, g_fieldBrush, g_buttonBrush, g_hoverBrush,
                         g_pressedBrush, g_borderBrush}) {
        if (brush != nullptr) {
            DeleteObject(brush);
        }
    }
    g_panelBrush = nullptr;
    g_fieldBrush = nullptr;
    g_buttonBrush = nullptr;
    g_hoverBrush = nullptr;
    g_pressedBrush = nullptr;
    g_borderBrush = nullptr;
}

} // namespace cflap::ui
