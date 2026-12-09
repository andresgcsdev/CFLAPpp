#include "cflap/ui/sidebar.h"

#include "cflap/ui/canvas_renderer.h"

#include <uxtheme.h>

#include <algorithm>
#include <cstring>

namespace cflap::ui {
namespace {

constexpr int kSharedGroup = 0;
constexpr int kStateGroup = 1;
constexpr int kTransitionGroup = 2;

HWND createControl(HWND owner, const char* type, const char* text, DWORD style,
                   int id, int x, int y, int width, int height) {
    RECT client{};
    GetClientRect(owner, &client);
    x += std::max(0, static_cast<int>(client.right) - kSidebarWidth);
    y += kToolbarHeight;
    if (std::strcmp(type, "BUTTON") == 0) {
        style |= BS_OWNERDRAW;
    }
    HWND control = CreateWindowExA(
        0, type, text, WS_CHILD | style, x, y, width, height,
        owner, reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)),
        GetModuleHandleA(nullptr), nullptr);
    SendMessageA(control, WM_SETFONT,
                 reinterpret_cast<WPARAM>(GetStockObject(DEFAULT_GUI_FONT)), TRUE);
    return control;
}

void createLabel(HWND owner, SidebarControls& controls, const char* text,
                 int x, int y, int width, int group) {
    HWND label = createControl(owner, "STATIC", text, SS_LEFT, 0,
                               x, y, width, 20);
    controls.labels.push_back({label, x, y, width, group});
}

void showControl(HWND control, bool visible) {
    if (control != nullptr) {
        ShowWindow(control, visible ? SW_SHOW : SW_HIDE);
    }
}

} // namespace

SidebarControls createSidebar(HWND owner) {
    SidebarControls controls;
    controls.close = createControl(owner, "BUTTON", "X", BS_PUSHBUTTON,
                                   IdCloseSidebar, 0, 0, 32, 26);

    createLabel(owner, controls, "STATE", 14, 12, 180, kStateGroup);
    createLabel(owner, controls, "State name", 14, 38, 110, kStateGroup);
    controls.stateName = createControl(
        owner, "EDIT", "q0", WS_BORDER | ES_AUTOHSCROLL,
        IdStateName, 14, 58, 300, 25);
    controls.selectedState = createControl(
        owner, "STATIC", "", SS_LEFT, IdSelectedState, 14, 90, 310, 20);
    controls.renameState = createControl(
        owner, "BUTTON", "Apply State Name", BS_PUSHBUTTON, IdRenameState,
        14, 118, 312, 28);

    createLabel(owner, controls, "TRANSITION", 14, 12, 180, kTransitionGroup);
    controls.transitionDetails = createControl(
        owner, "STATIC", "", SS_LEFT, IdTransitionDetails, 14, 38, 312, 20);
    createLabel(owner, controls, "From", 14, 64, 130, kTransitionGroup);
    createLabel(owner, controls, "To", 176, 64, 130, kTransitionGroup);
    controls.fromState = createControl(
        owner, "COMBOBOX", "", CBS_DROPDOWNLIST | WS_VSCROLL,
        IdFromState, 14, 83, 145, 180);
    controls.toState = createControl(
        owner, "COMBOBOX", "", CBS_DROPDOWNLIST | WS_VSCROLL,
        IdToState, 176, 83, 150, 180);
    createLabel(owner, controls, "Read", 14, 120, 60, kTransitionGroup);
    createLabel(owner, controls, "Write", 91, 120, 60, kTransitionGroup);
    createLabel(owner, controls, "Move", 168, 120, 60, kTransitionGroup);
    controls.readSymbol = createControl(
        owner, "EDIT", "", WS_BORDER | ES_AUTOHSCROLL,
        IdReadSymbol, 14, 139, 64, 25);
    controls.writeSymbol = createControl(
        owner, "EDIT", "", WS_BORDER | ES_AUTOHSCROLL,
        IdWriteSymbol, 91, 139, 64, 25);
    controls.move = createControl(
        owner, "COMBOBOX", "", CBS_DROPDOWNLIST,
        IdMove, 168, 139, 76, 100);
    SendMessageA(controls.move, CB_ADDSTRING, 0,
                 reinterpret_cast<LPARAM>("L"));
    SendMessageA(controls.move, CB_ADDSTRING, 0,
                 reinterpret_cast<LPARAM>("R"));
    SendMessageA(controls.move, CB_ADDSTRING, 0,
                 reinterpret_cast<LPARAM>("S"));
    SendMessageA(controls.move, CB_SETCURSEL, 2, 0);
    controls.applyTransition = createControl(
        owner, "BUTTON", "Apply Transition", BS_PUSHBUTTON,
        IdApplyTransition, 14, 174, 312, 28);

    createLabel(owner, controls, "SIMULATION", 14, 220, 180, kSharedGroup);
    createLabel(owner, controls, "Input alphabet / blank", 14, 246, 220,
                kSharedGroup);
    controls.inputAlphabet = createControl(
        owner, "EDIT", "ab", WS_BORDER | ES_AUTOHSCROLL,
        IdInputAlphabet, 14, 266, 230, 25);
    controls.blankSymbol = createControl(
        owner, "EDIT", "_", WS_BORDER | ES_AUTOHSCROLL,
        IdBlankSymbol, 260, 266, 48, 25);
    controls.applyConfiguration = createControl(
        owner, "BUTTON", "Apply LBA Settings", BS_PUSHBUTTON,
        IdApplyConfiguration, 14, 300, 312, 28);
    createLabel(owner, controls, "Input word (epsilon = empty)", 14, 338, 300,
                kSharedGroup);
    controls.inputWord = createControl(
        owner, "EDIT", "", WS_BORDER | ES_AUTOHSCROLL,
        IdInputWord, 14, 358, 312, 25);
    controls.run = createControl(
        owner, "BUTTON", "Run LBA", BS_PUSHBUTTON, IdRun,
        14, 392, 312, 30);
    createLabel(owner, controls, "RESULT / ACCEPTING TRACE", 14, 432, 300,
                kSharedGroup);
    controls.output = createControl(
        owner, "EDIT", "Select an object or run an input.",
        WS_BORDER | ES_MULTILINE | ES_AUTOVSCROLL | ES_READONLY | WS_VSCROLL,
        IdOutput, 14, 452, 312, 120);
    SetWindowTheme(controls.output, L"DarkMode_Explorer", nullptr);
    SetWindowTheme(controls.fromState, L"DarkMode_Explorer", nullptr);
    SetWindowTheme(controls.toState, L"DarkMode_Explorer", nullptr);
    SetWindowTheme(controls.move, L"DarkMode_Explorer", nullptr);
    return controls;
}

void layoutSidebar(HWND owner, SidebarControls& controls, bool visible) {
    if (!visible) {
        return;
    }

    RECT client{};
    GetClientRect(owner, &client);
    const int clientWidth = static_cast<int>(client.right);
    const int clientHeight = static_cast<int>(client.bottom);
    const int panelX = std::max(0, clientWidth - kSidebarWidth);
    const int panelWidth = std::max(1, clientWidth - panelX - 14);
    const auto move = [panelX, panelWidth](HWND control, int y, int xOffset = 14,
                                           int width = -1, int height = 25) {
        if (control != nullptr) {
            MoveWindow(control, panelX + xOffset, kToolbarHeight + y,
                       width < 0 ? std::max(1, panelWidth - xOffset) : width,
                       height, TRUE);
        }
    };

    for (const auto& label : controls.labels) {
        MoveWindow(label.window, panelX + label.x, kToolbarHeight + label.y,
                   label.width, 20, TRUE);
    }
    move(controls.close, 8, panelWidth - 46, 32, 26);
    move(controls.stateName, 58, 14, panelWidth - 28, 25);
    move(controls.selectedState, 90, 14, panelWidth - 14, 20);
    move(controls.renameState, 118, 14, panelWidth - 14, 28);
    move(controls.transitionDetails, 38, 14, panelWidth - 14, 20);
    move(controls.fromState, 83, 14, (panelWidth - 45) / 2, 180);
    move(controls.toState, 83, 31 + (panelWidth - 45) / 2,
         (panelWidth - 45) / 2, 180);
    move(controls.readSymbol, 139, 14, 64);
    move(controls.writeSymbol, 139, 91, 64);
    move(controls.move, 139, 168, 76, 100);
    move(controls.applyTransition, 174, 14, panelWidth - 14, 28);
    move(controls.inputAlphabet, 266, 14, panelWidth - 84);
    move(controls.blankSymbol, 266, panelWidth - 62, 48);
    move(controls.applyConfiguration, 300, 14, panelWidth - 14, 28);
    move(controls.inputWord, 358, 14, panelWidth - 14);
    move(controls.run, 392, 14, panelWidth - 14, 30);
    move(controls.output, 452, 14, panelWidth - 14,
         std::max(45, clientHeight - kToolbarHeight - 466));
}

void setSidebarMode(SidebarControls& controls, SidebarMode mode) {
    controls.mode = mode;
    const bool visible = mode != SidebarMode::Hidden;
    showControl(controls.close, visible);
    for (const auto& label : controls.labels) {
        const bool groupVisible =
            label.group == kSharedGroup ||
            (mode == SidebarMode::State && label.group == kStateGroup) ||
            (mode == SidebarMode::Transition &&
             label.group == kTransitionGroup);
        showControl(label.window, visible && groupVisible);
    }

    const bool stateVisible = mode == SidebarMode::State;
    const bool transitionVisible = mode == SidebarMode::Transition;
    showControl(controls.stateName, stateVisible);
    showControl(controls.selectedState, stateVisible);
    showControl(controls.renameState, stateVisible);
    showControl(controls.transitionDetails, transitionVisible);
    showControl(controls.fromState, transitionVisible);
    showControl(controls.toState, transitionVisible);
    showControl(controls.readSymbol, transitionVisible);
    showControl(controls.writeSymbol, transitionVisible);
    showControl(controls.move, transitionVisible);
    showControl(controls.applyTransition, transitionVisible);
    showControl(controls.inputAlphabet, visible);
    showControl(controls.blankSymbol, visible);
    showControl(controls.applyConfiguration,
                mode == SidebarMode::Configuration);
    showControl(controls.inputWord, visible);
    showControl(controls.run, visible);
    showControl(controls.output, visible);
}

void refreshStateSelectors(const SidebarControls& controls,
                           const LbaAutomaton& automaton) {
    for (HWND combo : {controls.fromState, controls.toState}) {
        SendMessageA(combo, CB_RESETCONTENT, 0, 0);
        for (const auto& state : automaton.states) {
            SendMessageA(combo, CB_ADDSTRING, 0,
                         reinterpret_cast<LPARAM>(state.name.c_str()));
        }
        if (!automaton.states.empty()) {
            SendMessageA(combo, CB_SETCURSEL, 0, 0);
        }
    }
}

void updateSidebarSelection(const SidebarControls& controls,
                            const ToolbarControls& toolbar,
                            const LbaAutomaton& automaton, int selectedState) {
    if (selectedState >= 0 &&
        static_cast<std::size_t>(selectedState) < automaton.states.size()) {
        const auto& state = automaton.states[static_cast<std::size_t>(selectedState)];
        std::string label = "State: " + state.name;
        if (automaton.startState == selectedState) {
            label += "  [start]";
        }
        if (state.accepting) {
            label += "  [final]";
        }
        SetWindowTextA(controls.stateName, state.name.c_str());
        SetWindowTextA(controls.selectedState, label.c_str());
        updateFinalStateButton(toolbar, state.accepting);
    }
}

void updateSidebarTransition(const SidebarControls& controls,
                             const LbaAutomaton& automaton,
                             int selectedTransition) {
    if (selectedTransition < 0 ||
        static_cast<std::size_t>(selectedTransition) >=
            automaton.transitions.size()) {
        return;
    }
    const auto& transition =
        automaton.transitions[static_cast<std::size_t>(selectedTransition)];
    const auto& from = automaton.states[static_cast<std::size_t>(transition.from)];
    const auto& to = automaton.states[static_cast<std::size_t>(transition.to)];
    const std::string readDisplay =
        transition.read == '\0' ? "<invalid>" : std::string(1, transition.read);
    const std::string writeDisplay =
        transition.write == '\0' ? "<invalid>" : std::string(1, transition.write);
    std::string details = from.name + " -> " + to.name + "    " +
                          readDisplay + "/" + writeDisplay + "," +
                          transition.move;
    SendMessageA(controls.fromState, CB_SETCURSEL, transition.from, 0);
    SendMessageA(controls.toState, CB_SETCURSEL, transition.to, 0);
    const char read[2] = {transition.read, '\0'};
    const char write[2] = {transition.write, '\0'};
    const HWND owner = GetParent(controls.readSymbol);
    SetWindowTextA(GetDlgItem(owner, IdReadSymbol), read);
    SetWindowTextA(GetDlgItem(owner, IdWriteSymbol), write);
    SetWindowTextA(controls.transitionDetails, details.c_str());
    const LRESULT moveIndex =
        transition.move == 'L' ? 0 : (transition.move == 'R' ? 1 : 2);
    SendMessageA(controls.move, CB_SETCURSEL, moveIndex, 0);
}

} // namespace cflap::ui
