#include "cflap/ui/toolbar.h"

#include "cflap/ui/canvas_renderer.h"

#include <algorithm>

namespace cflap::ui {
namespace {

HWND createToolbarButton(HWND owner, const char* text, int id) {
    HWND button = CreateWindowExA(
        0, "BUTTON", text, WS_CHILD | WS_VISIBLE | BS_OWNERDRAW,
        0, 0, 1, 1, owner,
        reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)),
        GetModuleHandleA(nullptr), nullptr);
    SendMessageA(button, WM_SETFONT,
                 reinterpret_cast<WPARAM>(GetStockObject(DEFAULT_GUI_FONT)), TRUE);
    return button;
}

} // namespace

ToolbarControls createToolbar(HWND owner) {
    ToolbarControls controls;
    controls.selectTool = createToolbarButton(owner, "Select", IdSelectTool);
    controls.panTool = createToolbarButton(owner, "Pan", IdPanTool);
    controls.placeState = createToolbarButton(owner, "Place State", IdPlaceState);
    controls.addTransition =
        createToolbarButton(owner, "Add Transition", IdAddTransition);
    controls.setStart = createToolbarButton(owner, "Set Start", IdSetStart);
    controls.toggleAccept = createToolbarButton(owner, "Make Final", IdToggleAccept);
    controls.deleteState = createToolbarButton(owner, "Delete", IdDeleteState);
    controls.configuration =
        createToolbarButton(owner, "LBA Setup", IdConfigureLba);
    controls.load = createToolbarButton(owner, "Open", IdLoad);
    controls.save = createToolbarButton(owner, "Save", IdSave);
    return controls;
}

void layoutToolbar(HWND owner, const ToolbarControls& controls) {
    RECT client{};
    GetClientRect(owner, &client);
    const int width = static_cast<int>(client.right);
    constexpr int y = 38;
    constexpr int height = 28;
    constexpr int gap = 8;
    const auto place = [y, height](HWND control, int x, int buttonWidth) {
        MoveWindow(control, x, y, buttonWidth, height, TRUE);
    };

    int x = 14;
    place(controls.selectTool, x, 64);
    x += 64 + gap;
    place(controls.panTool, x, 64);
    x += 64 + gap;
    place(controls.placeState, x, 96);
    x += 96 + gap;
    place(controls.addTransition, x, 112);
    x += 112 + gap;
    place(controls.setStart, x, 80);
    x += 80 + gap;
    place(controls.toggleAccept, x, 90);
    x += 90 + gap;
    place(controls.deleteState, x, 60);
    x += 60 + gap;
    place(controls.configuration, x, 72);
    x += 72 + gap;

    place(controls.load, std::max(x + gap, width - 178), 76);
    place(controls.save, std::max(x + gap + 84, width - 90), 76);
}

void updateFinalStateButton(const ToolbarControls& controls, bool accepting) {
    SetWindowTextA(controls.toggleAccept, accepting ? "Unset Final" : "Make Final");
}

} // namespace cflap::ui
