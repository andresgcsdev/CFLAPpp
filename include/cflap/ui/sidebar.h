#pragma once

#include "cflap/model.h"
#include "cflap/ui/toolbar.h"

#include <windows.h>

#include <vector>

namespace cflap::ui {


struct SidebarLabel {
    HWND window = nullptr;
    int x = 0;
    int y = 0;
    int width = 0;
    int group = 0;
};

enum class SidebarMode {
    Hidden,
    State,
    Transition,
    Configuration,
};

struct SidebarControls {
    HWND close = nullptr;
    HWND stateName = nullptr;
    HWND selectedState = nullptr;
    HWND renameState = nullptr;
    HWND transitionDetails = nullptr;
    HWND fromState = nullptr;
    HWND toState = nullptr;
    HWND readSymbol = nullptr;
    HWND writeSymbol = nullptr;
    HWND move = nullptr;
    HWND applyTransition = nullptr;
    HWND inputAlphabet = nullptr;
    HWND blankSymbol = nullptr;
    HWND applyConfiguration = nullptr;
    HWND inputWord = nullptr;
    HWND output = nullptr;
    HWND run = nullptr;
    std::vector<SidebarLabel> labels;
    SidebarMode mode = SidebarMode::Hidden;
};

SidebarControls createSidebar(HWND owner);
void layoutSidebar(HWND owner, SidebarControls& controls, bool visible);
void setSidebarMode(SidebarControls& controls, SidebarMode mode);
void refreshStateSelectors(const SidebarControls& controls,
                           const LbaAutomaton& automaton);
void updateSidebarSelection(const SidebarControls& controls,
                            const ToolbarControls& toolbar,
                            const LbaAutomaton& automaton, int selectedState);
void updateSidebarTransition(const SidebarControls& controls,
                             const LbaAutomaton& automaton,
                             int selectedTransition);

} // namespace cflap::ui
