#pragma once

#include <windows.h>

namespace cflap::ui {

enum ControlId {
    IdStateName = 1001,
    IdSelectedState,
    IdFromState,
    IdToState,
    IdReadSymbol,
    IdWriteSymbol,
    IdMove,
    IdInputAlphabet,
    IdBlankSymbol,
    IdInputWord,
    IdRun,
    IdOutput,
    IdSelectTool,
    IdPlaceState,
    IdAddTransition,
    IdSetStart,
    IdToggleAccept,
    IdDeleteState,
    IdRenameState,
    IdSave,
    IdLoad,
    IdTransitionDetails,
    IdCloseSidebar,
    IdApplyTransition,
    IdConfigureLba,
    IdApplyConfiguration,
    IdPanTool,
};

struct ToolbarControls {
    HWND selectTool = nullptr;
    HWND panTool = nullptr;
    HWND placeState = nullptr;
    HWND addTransition = nullptr;
    HWND setStart = nullptr;
    HWND toggleAccept = nullptr;
    HWND deleteState = nullptr;
    HWND configuration = nullptr;
    HWND save = nullptr;
    HWND load = nullptr;
};

ToolbarControls createToolbar(HWND owner);
void layoutToolbar(HWND owner, const ToolbarControls& controls);
void updateFinalStateButton(const ToolbarControls& controls, bool accepting);

} // namespace cflap::ui
