#include "cflap/model.h"
#include "cflap/simulator.h"
#include "cflap/state_names.h"
#include "cflap/ui/canvas_renderer.h"
#include "cflap/ui/dark_theme.h"
#include "cflap/ui/file_dialogs.h"
#include "cflap/ui/gui.h"
#include "cflap/ui/sidebar.h"
#include "cflap/ui/toolbar.h"
#include "cflap/validation.h"
#include "app_icon_resource.h"

#include <windows.h>
#include <windowsx.h>

#include <algorithm>
#include <cmath>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

namespace cflap::ui {
namespace {

constexpr char kWindowClass[] = "CFLAPWindow";

LbaAutomaton g_automaton;
HWND g_window = nullptr;
SidebarControls g_sidebar;
ToolbarControls g_toolbar;
bool g_placingState = false;
bool g_addingTransition = false;
bool g_panToolActive = false;
int g_selected = -1;
int g_selectedTransition = -1;
int g_dragged = -1;
int g_transitionFrom = -1;
int g_dragOffsetX = 0;
int g_dragOffsetY = 0;
POINT g_transitionCursor{};
int g_scrollX = 0;
int g_scrollY = 0;
double g_zoom = 1.0;
int g_maxScrollX = 0;
int g_maxScrollY = 0;
bool g_panningCanvas = false;
UINT g_panButtonMask = 0;
POINT g_panStartCursor{};
int g_panStartScrollX = 0;
int g_panStartScrollY = 0;
HDC g_canvasBufferDc = nullptr;
HBITMAP g_canvasBufferBitmap = nullptr;
HBITMAP g_canvasBufferPreviousBitmap = nullptr;
int g_canvasBufferWidth = 0;
int g_canvasBufferHeight = 0;
void invalidateCanvas(HWND window);

void refreshStateCombos() {
    refreshStateSelectors(g_sidebar, g_automaton);
}

void updateSelectedStateLabel() {
    updateSidebarSelection(g_sidebar, g_toolbar, g_automaton, g_selected);
}

void setOutput(const std::string& text);

bool sidebarVisible() {
    return g_sidebar.mode != SidebarMode::Hidden;
}

void setPanToolActive(bool active) {
    g_panToolActive = active;
    if (g_toolbar.panTool != nullptr) {
        if (active) {
            SetPropA(g_toolbar.panTool, kPanToolActiveProperty,
                     reinterpret_cast<HANDLE>(1));
        } else {
            RemovePropA(g_toolbar.panTool, kPanToolActiveProperty);
        }
        InvalidateRect(g_toolbar.panTool, nullptr, TRUE);
    }
}

int canvasWidth(HWND window) {
    RECT client{};
    GetClientRect(window, &client);
    return std::max(0, static_cast<int>(client.right) -
                           (sidebarVisible() ? kSidebarWidth : 0));
}

int canvasHeight(HWND window) {
    RECT client{};
    GetClientRect(window, &client);
    return std::max(0, static_cast<int>(client.bottom) - kToolbarHeight);
}

int canvasBottom(HWND window) {
    RECT client{};
    GetClientRect(window, &client);
    return static_cast<int>(client.bottom);
}

void updateCanvasPanBounds(HWND window) {
    const int pageWidth =
        std::max(1, static_cast<int>(std::ceil(canvasWidth(window) / g_zoom)));
    const int pageHeight =
        std::max(1, static_cast<int>(std::ceil(canvasHeight(window) / g_zoom)));
    int contentWidth = std::max(3000, pageWidth * 4);
    int contentHeight = std::max(3000, pageHeight * 4);
    for (const auto& state : g_automaton.states) {
        contentWidth = std::max(contentWidth,
                                state.x + pageWidth + kStateRadius);
        contentHeight = std::max(contentHeight,
                                 state.y - kToolbarHeight + pageHeight +
                                     kStateRadius);
    }

    g_maxScrollX = std::max(0, contentWidth - pageWidth);
    g_maxScrollY = std::max(0, contentHeight - pageHeight);
    g_scrollX = std::clamp(g_scrollX, 0, g_maxScrollX);
    g_scrollY = std::clamp(g_scrollY, 0, g_maxScrollY);
}

void zoomCanvasAtCursor(HWND window, POINT cursor, int delta) {
    constexpr double kMinimumZoom = 0.25;
    constexpr double kMaximumZoom = 3.0;
    const double nextZoom = std::clamp(
        g_zoom * std::pow(1.1, static_cast<double>(delta) / WHEEL_DELTA),
        kMinimumZoom, kMaximumZoom);
    if (nextZoom == g_zoom) {
        return;
    }

    const double worldX = g_scrollX + cursor.x / g_zoom;
    const double worldY =
        g_scrollY + (cursor.y - kToolbarHeight) / g_zoom;
    g_zoom = nextZoom;
    g_scrollX = std::max(
        0, static_cast<int>(std::lround(worldX - cursor.x / g_zoom)));
    g_scrollY = std::max(
        0, static_cast<int>(std::lround(
               worldY - (cursor.y - kToolbarHeight) / g_zoom)));
    updateCanvasPanBounds(window);
    invalidateCanvas(window);
}

POINT canvasPointToWorld(int x, int y) {
    return {
        static_cast<LONG>(std::lround(g_scrollX + x / g_zoom)),
        static_cast<LONG>(std::lround(
            kToolbarHeight + g_scrollY + (y - kToolbarHeight) / g_zoom))};
}

void invalidateWindow(HWND window) {
    InvalidateRect(window, nullptr, FALSE);
}

void setSidebar(HWND window, SidebarMode mode) {
    if (mode != SidebarMode::Hidden) {
        layoutSidebar(window, g_sidebar, true);
    }
    setSidebarMode(g_sidebar, mode);
    updateCanvasPanBounds(window);
    invalidateWindow(window);
}

void showStateProperties(HWND window, int stateIndex) {
    if (stateIndex < 0 ||
        static_cast<std::size_t>(stateIndex) >= g_automaton.states.size()) {
        return;
    }
    g_selected = stateIndex;
    g_selectedTransition = -1;
    refreshStateCombos();
    layoutSidebar(window, g_sidebar, true);
    setSidebarMode(g_sidebar, SidebarMode::State);
    updateSelectedStateLabel();
    updateCanvasPanBounds(window);
    invalidateWindow(window);
}

void showTransitionProperties(HWND window, int transitionIndex) {
    if (transitionIndex < 0 ||
        static_cast<std::size_t>(transitionIndex) >=
            g_automaton.transitions.size()) {
        return;
    }
    g_selected = -1;
    g_selectedTransition = transitionIndex;
    refreshStateCombos();
    layoutSidebar(window, g_sidebar, true);
    setSidebarMode(g_sidebar, SidebarMode::Transition);
    updateSidebarTransition(g_sidebar, g_automaton, transitionIndex);
    updateCanvasPanBounds(window);
    invalidateWindow(window);
}

void prepareNextStateName() {
    const auto name = suggestNextStateName(g_automaton);
    if (name) {
        SetWindowTextA(g_sidebar.stateName, name->c_str());
    } else {
        SetWindowTextA(g_sidebar.stateName, "");
        setOutput("No automatic q-state numbers remain.");
    }
}

void setOutput(const std::string& text) {
    SetWindowTextA(GetDlgItem(g_window, IdOutput), text.c_str());
}

void showError(const std::string& message) {
    MessageBoxA(g_window, message.c_str(), "CFLAP++", MB_OK | MB_ICONERROR);
}

void releaseCanvasBuffer() {
    if (g_canvasBufferDc != nullptr) {
        if (g_canvasBufferPreviousBitmap != nullptr) {
            SelectObject(g_canvasBufferDc, g_canvasBufferPreviousBitmap);
        }
        DeleteDC(g_canvasBufferDc);
    }
    if (g_canvasBufferBitmap != nullptr) {
        DeleteObject(g_canvasBufferBitmap);
    }
    g_canvasBufferDc = nullptr;
    g_canvasBufferBitmap = nullptr;
    g_canvasBufferPreviousBitmap = nullptr;
    g_canvasBufferWidth = 0;
    g_canvasBufferHeight = 0;
}

bool ensureCanvasBuffer(HDC target, int width, int height) {
    if (g_canvasBufferDc != nullptr && g_canvasBufferWidth == width &&
        g_canvasBufferHeight == height) {
        return true;
    }

    releaseCanvasBuffer();
    g_canvasBufferDc = CreateCompatibleDC(target);
    if (g_canvasBufferDc == nullptr) {
        return false;
    }
    g_canvasBufferBitmap = CreateCompatibleBitmap(target, width, height);
    if (g_canvasBufferBitmap == nullptr) {
        releaseCanvasBuffer();
        return false;
    }
    const HGDIOBJ previous =
        SelectObject(g_canvasBufferDc, g_canvasBufferBitmap);
    if (previous == nullptr || previous == HGDI_ERROR) {
        releaseCanvasBuffer();
        return false;
    }
    g_canvasBufferPreviousBitmap = static_cast<HBITMAP>(previous);
    g_canvasBufferWidth = width;
    g_canvasBufferHeight = height;
    return true;
}

void paintCanvas(HWND window) {
    PAINTSTRUCT paint{};
    HDC target = BeginPaint(window, &paint);
    RECT client{};
    GetClientRect(window, &client);
    const int width = static_cast<int>(client.right);
    const int height = static_cast<int>(client.bottom);
    if (width > 0 && height > 0 &&
        ensureCanvasBuffer(target, width, height)) {
        paintDiagram(g_canvasBufferDc, client, g_automaton,
                     g_selected, g_selectedTransition, g_placingState,
                     g_addingTransition, g_transitionFrom,
                     g_transitionCursor, sidebarVisible(), g_scrollX,
                     g_scrollY, g_zoom);
        if (!BitBlt(target, paint.rcPaint.left, paint.rcPaint.top,
                    paint.rcPaint.right - paint.rcPaint.left,
                    paint.rcPaint.bottom - paint.rcPaint.top,
                    g_canvasBufferDc, paint.rcPaint.left, paint.rcPaint.top,
                    SRCCOPY)) {
            paintDiagram(target, client, g_automaton, g_selected,
                         g_selectedTransition, g_placingState,
                         g_addingTransition, g_transitionFrom,
                         g_transitionCursor, sidebarVisible(), g_scrollX,
                         g_scrollY, g_zoom);
        }
    } else {
        paintDiagram(target, client, g_automaton, g_selected,
                     g_selectedTransition, g_placingState,
                     g_addingTransition, g_transitionFrom,
                     g_transitionCursor, sidebarVisible(), g_scrollX,
                     g_scrollY, g_zoom);
    }
    EndPaint(window, &paint);
}

void invalidateCanvas(HWND window) {
    RECT damage{
        0,
        kToolbarHeight,
        canvasWidth(window),
        canvasBottom(window),
    };
    InvalidateRect(window, &damage, FALSE);
}

void updateAlphabetFromControls() {
    char alphabet[256]{};
    char blank[8]{};
    GetWindowTextA(g_sidebar.inputAlphabet, alphabet,
                   static_cast<int>(sizeof(alphabet)));
    GetWindowTextA(g_sidebar.blankSymbol, blank,
                   static_cast<int>(sizeof(blank)));
    g_automaton.inputAlphabet = alphabet;
    if (std::string(blank).size() == 1) {
        g_automaton.blankSymbol = blank[0];
    }
}

void runSimulation() {
    updateAlphabetFromControls();
    char input[2048]{};
    GetWindowTextA(g_sidebar.inputWord, input, static_cast<int>(sizeof(input)));
    char blank[8]{};
    GetWindowTextA(g_sidebar.blankSymbol, blank,
                   static_cast<int>(sizeof(blank)));
    if (std::string(blank).size() != 1) {
        showError("The blank symbol must be exactly one character.");
        return;
    }

    const LbaSimulationResult result = simulateLba(g_automaton, input);
    if (!result.error.empty()) {
        showError(result.error);
        return;
    }

    std::ostringstream output;
    if (result.accepted) {
        output << "ACCEPTED - one accepting computation:\r\n";
        for (std::size_t step = 0; step < result.path.size(); ++step) {
            const auto& configuration = result.path[step];
            output << step << ". " << g_automaton.states[
                static_cast<std::size_t>(configuration.state)].name << "  ";
            for (std::size_t cell = 0; cell < configuration.tape.size(); ++cell) {
                if (cell == configuration.head) {
                    output << '[' << configuration.tape[cell] << ']';
                } else {
                    output << ' ' << configuration.tape[cell] << ' ';
                }
            }
            output << "\r\n";
        }
    } else if (result.limitReached) {
        output << "INCONCLUSIVE - search reached the "
               << kConfigurationLimit << " configuration limit.\r\n";
    } else {
        output << "REJECTED - no accepting computation exists.\r\n";
    }
    output << "Configurations explored: " << result.exploredConfigurations;
    setOutput(output.str());
}

bool saveAutomaton() {
    updateAlphabetFromControls();
    char blank[8]{};
    GetWindowTextA(g_sidebar.blankSymbol, blank,
                   static_cast<int>(sizeof(blank)));
    if (std::string(blank).size() != 1) {
        showError("The blank symbol must be exactly one character.");
        return false;
    }
    g_automaton.blankSymbol = blank[0];

    std::string error;
    if (!saveAutomatonDialog(g_window, g_automaton, error)) {
        if (!error.empty()) {
            showError(error);
        }
        return false;
    }
    setOutput("Automaton saved.");
    return true;
}

bool loadAutomaton() {
    LbaAutomaton loaded;
    std::string error;
    if (!loadAutomatonDialog(g_window, loaded, error)) {
        if (!error.empty()) {
            showError(error);
        }
        return false;
    }

    g_automaton = std::move(loaded);
    for (auto& state : g_automaton.states) {
        state.y = std::max(state.y, kToolbarHeight + kStateRadius + 8);
    }
    g_selected = -1;
    g_selectedTransition = -1;
    g_placingState = false;
    g_addingTransition = false;
    g_transitionFrom = -1;
    setSidebar(g_window, SidebarMode::Hidden);
    SetWindowTextA(g_sidebar.inputAlphabet, g_automaton.inputAlphabet.c_str());
    const std::string blankText(1, g_automaton.blankSymbol);
    SetWindowTextA(g_sidebar.blankSymbol, blankText.c_str());
    refreshStateCombos();
    updateSelectedStateLabel();
    prepareNextStateName();
    setOutput("Automaton loaded.");
    invalidateCanvas(g_window);
    return true;
}

bool addStateAt(int x, int y) {
    char nameBuffer[128]{};
    GetWindowTextA(g_sidebar.stateName, nameBuffer,
                   static_cast<int>(sizeof(nameBuffer)));
    const std::string name(nameBuffer);
    if (name.empty() || name.find_first_of(" \t\r\n") != std::string::npos) {
        showError("Enter a non-empty state name without spaces.");
        return false;
    }
    if (std::any_of(g_automaton.states.begin(), g_automaton.states.end(),
                    [&name](const LbaState& state) { return state.name == name; })) {
        showError("A state with that name already exists.");
        return false;
    }

    x = std::max(kStateRadius + 8, x);
    y = std::max(kToolbarHeight + kStateRadius + 8, y);
    recordCreatedStateName(g_automaton, name);
    g_automaton.states.push_back({name, x, y, false});
    g_selected = static_cast<int>(g_automaton.states.size() - 1);
    g_selectedTransition = -1;
    if (g_automaton.startState < 0) {
        g_automaton.startState = g_selected;
    }
    g_placingState = false;
    refreshStateCombos();
    updateSelectedStateLabel();

    prepareNextStateName();
    updateCanvasPanBounds(g_window);
    invalidateCanvas(g_window);
    return true;
}

int selectedComboIndex(HWND combo) {
    const LRESULT selection = SendMessageA(combo, CB_GETCURSEL, 0, 0);
    return selection == CB_ERR ? -1 : static_cast<int>(selection);
}

int stateAt(int x, int y) {
    for (std::size_t i = g_automaton.states.size(); i > 0; --i) {
        const auto& state = g_automaton.states[i - 1];
        const int dx = x - state.x;
        const int dy = y - state.y;
        if (dx * dx + dy * dy <= kStateRadius * kStateRadius) {
            return static_cast<int>(i - 1);
        }
    }
    return -1;
}

double distanceToSegment(int x, int y, const LbaState& from,
                         const LbaState& to) {
    const double dx = static_cast<double>(to.x - from.x);
    const double dy = static_cast<double>(to.y - from.y);
    const double lengthSquared = dx * dx + dy * dy;
    if (lengthSquared == 0.0) {
        return std::hypot(static_cast<double>(x - from.x),
                          static_cast<double>(y - from.y));
    }
    const double projection = std::clamp(
        ((x - from.x) * dx + (y - from.y) * dy) / lengthSquared, 0.0, 1.0);
    const double nearestX = from.x + projection * dx;
    const double nearestY = from.y + projection * dy;
    return std::hypot(x - nearestX, y - nearestY);
}

int transitionAt(int x, int y) {
    constexpr double kHitRadius = 9.0;
    for (std::size_t i = g_automaton.transitions.size(); i > 0; --i) {
        const auto& transition = g_automaton.transitions[i - 1];
        const auto& from =
            g_automaton.states[static_cast<std::size_t>(transition.from)];
        const auto& to =
            g_automaton.states[static_cast<std::size_t>(transition.to)];
        if (transition.from == transition.to) {
            const int dx = std::abs(x - from.x);
            const int dy = y - from.y;
            if (dx <= 38 && dy >= -84 && dy <= -kStateRadius + 10) {
                return static_cast<int>(i - 1);
            }
        } else {
            const int midX = (from.x + to.x) / 2;
            const int midY = (from.y + to.y) / 2;
            const bool labelHit =
                std::abs(x - midX) <= 60 && y >= midY - 24 && y <= midY - 4;
            if (labelHit || distanceToSegment(x, y, from, to) <= kHitRadius) {
                return static_cast<int>(i - 1);
            }
        }
    }
    return -1;
}

void addTransition(int from, int to) {
    if (from < 0 || to < 0 ||
        static_cast<std::size_t>(from) >= g_automaton.states.size() ||
        static_cast<std::size_t>(to) >= g_automaton.states.size()) {
        return;
    }
    char blank[8]{};
    GetWindowTextA(g_sidebar.blankSymbol, blank,
                   static_cast<int>(sizeof(blank)));
    if (std::string(blank).size() != 1) {
        showError("The blank symbol must be exactly one character.");
        return;
    }
    g_automaton.blankSymbol = blank[0];
    LbaTransition transition;
    transition.from = from;
    transition.to = to;
    transition.read = blank[0];
    transition.write = blank[0];
    transition.move = 'S';
    g_automaton.transitions.push_back(transition);
    g_selected = -1;
    g_selectedTransition =
        static_cast<int>(g_automaton.transitions.size() - 1);
    setOutput("Transition created: " +
              std::string(1, g_automaton.blankSymbol) + "/" +
              g_automaton.blankSymbol +
              ",S. Double-click it to edit its rule.");
    invalidateCanvas(g_window);
}

void applyTransitionEdit() {
    if (g_selectedTransition < 0 ||
        static_cast<std::size_t>(g_selectedTransition) >=
            g_automaton.transitions.size()) {
        return;
    }
    const int from = selectedComboIndex(g_sidebar.fromState);
    const int to = selectedComboIndex(g_sidebar.toState);
    char read[8]{};
    char write[8]{};
    GetWindowTextA(GetDlgItem(g_window, IdReadSymbol), read,
                   static_cast<int>(sizeof(read)));
    GetWindowTextA(GetDlgItem(g_window, IdWriteSymbol), write,
                   static_cast<int>(sizeof(write)));
    if (from < 0 || to < 0 || std::string(read).size() != 1 ||
        std::string(write).size() != 1) {
        showError("Choose endpoints and enter one-character read/write symbols.");
        return;
    }

    const LRESULT moveIndex = SendMessageA(g_sidebar.move, CB_GETCURSEL, 0, 0);
    if (moveIndex == CB_ERR) {
        showError("Choose L, R, or S as the transition move.");
        return;
    }
    const char move = moveIndex == 0 ? 'L' : (moveIndex == 1 ? 'R' : 'S');
    auto& transition =
        g_automaton.transitions[static_cast<std::size_t>(g_selectedTransition)];
    transition.from = from;
    transition.to = to;
    transition.read = read[0];
    transition.write = write[0];
    transition.move = move;
    updateSidebarTransition(g_sidebar, g_automaton, g_selectedTransition);
    setOutput("Transition updated: " + std::string(1, read[0]) + "/" +
              write[0] + "," + move + ".");
    invalidateCanvas(g_window);
}

void deleteSelectedObject() {
    if (g_selectedTransition >= 0 &&
        static_cast<std::size_t>(g_selectedTransition) <
            g_automaton.transitions.size()) {
        g_automaton.transitions.erase(
            g_automaton.transitions.begin() + g_selectedTransition);
        g_selectedTransition = -1;
        g_selected = -1;
        setSidebar(g_window, SidebarMode::Hidden);
        setOutput("Transition deleted.");
        invalidateCanvas(g_window);
        return;
    }
    if (g_selected < 0 ||
        static_cast<std::size_t>(g_selected) >= g_automaton.states.size()) {
        showError("Select a state on the canvas first.");
        return;
    }
    const int removed = g_selected;
    g_automaton.states.erase(g_automaton.states.begin() + removed);
    g_automaton.transitions.erase(
        std::remove_if(g_automaton.transitions.begin(), g_automaton.transitions.end(),
                       [removed](const LbaTransition& transition) {
                           return transition.from == removed || transition.to == removed;
                       }),
        g_automaton.transitions.end());
    for (auto& transition : g_automaton.transitions) {
        if (transition.from > removed) {
            --transition.from;
        }
        if (transition.to > removed) {
            --transition.to;
        }
    }
    if (g_automaton.startState == removed) {
        g_automaton.startState = -1;
    } else if (g_automaton.startState > removed) {
        --g_automaton.startState;
    }
    g_selected = -1;
    g_selectedTransition = -1;
    refreshStateCombos();
    setSidebar(g_window, SidebarMode::Hidden);
    prepareNextStateName();
    setOutput("State deleted.");
    invalidateCanvas(g_window);
}

void renameSelectedState() {
    if (g_selected < 0 ||
        static_cast<std::size_t>(g_selected) >= g_automaton.states.size()) {
        showError("Select a state on the canvas first.");
        return;
    }

    char nameBuffer[128]{};
    GetWindowTextA(g_sidebar.stateName, nameBuffer,
                   static_cast<int>(sizeof(nameBuffer)));
    const std::string name(nameBuffer);
    if (name.empty() || name.find_first_of(" \t\r\n") != std::string::npos) {
        showError("Enter a non-empty state name without spaces.");
        return;
    }
    for (std::size_t index = 0; index < g_automaton.states.size(); ++index) {
        if (static_cast<int>(index) != g_selected &&
            g_automaton.states[index].name == name) {
            showError("A state with that name already exists.");
            return;
        }
    }
    g_automaton.states[static_cast<std::size_t>(g_selected)].name = name;
    synchronizeNextStateId(g_automaton);
    refreshStateCombos();
    updateSelectedStateLabel();
    setOutput("State renamed.");
    invalidateCanvas(g_window);
}

void applyLbaConfiguration() {
    char alphabet[256]{};
    char blank[8]{};
    GetWindowTextA(g_sidebar.inputAlphabet, alphabet,
                   static_cast<int>(sizeof(alphabet)));
    GetWindowTextA(g_sidebar.blankSymbol, blank,
                   static_cast<int>(sizeof(blank)));
    if (std::string(blank).size() != 1) {
        showError("The blank symbol must be exactly one character.");
        return;
    }

    const std::string previousAlphabet = g_automaton.inputAlphabet;
    const char previousBlank = g_automaton.blankSymbol;
    g_automaton.inputAlphabet = alphabet;
    g_automaton.blankSymbol = blank[0];
    std::string error;
    if (!validateAutomaton(g_automaton, error)) {
        g_automaton.inputAlphabet = previousAlphabet;
        g_automaton.blankSymbol = previousBlank;
        showError(error);
        return;
    }
    setOutput("LBA settings applied.");
}

void handleCommand(HWND window, int id) {
    switch (id) {
    case IdPlaceState:
        {
            char currentName[128]{};
            GetWindowTextA(g_sidebar.stateName, currentName,
                           static_cast<int>(sizeof(currentName)));
            const bool nameAlreadyUsed = std::any_of(
                g_automaton.states.begin(), g_automaton.states.end(),
                [&currentName](const LbaState& state) {
                    return state.name == currentName;
                });
            if (nameAlreadyUsed) {
                prepareNextStateName();
            }
        }
        setPanToolActive(false);
        g_addingTransition = false;
        g_transitionFrom = -1;
        g_placingState = true;
        SetWindowTextA(g_toolbar.placeState, "Click Canvas...");
        SetWindowTextA(g_toolbar.addTransition, "Add Transition");
        setSidebar(window, SidebarMode::Hidden);
        SetFocus(window);
        invalidateCanvas(window);
        break;
    case IdSelectTool:
        setPanToolActive(false);
        g_placingState = false;
        g_addingTransition = false;
        g_transitionFrom = -1;
        SetWindowTextA(g_toolbar.placeState, "Place State");
        SetWindowTextA(g_toolbar.addTransition, "Add Transition");
        invalidateCanvas(window);
        break;
    case IdPanTool:
        setPanToolActive(!g_panToolActive);
        g_placingState = false;
        g_addingTransition = false;
        g_transitionFrom = -1;
        SetWindowTextA(g_toolbar.placeState, "Place State");
        SetWindowTextA(g_toolbar.addTransition, "Add Transition");
        SetFocus(window);
        invalidateCanvas(window);
        break;
    case IdAddTransition:
        setPanToolActive(false);
        g_placingState = false;
        g_addingTransition = true;
        g_transitionFrom = -1;
        SetWindowTextA(g_toolbar.placeState, "Place State");
        SetWindowTextA(g_toolbar.addTransition, "Drag Transition...");
        setSidebar(window, SidebarMode::Hidden);
        SetFocus(window);
        invalidateCanvas(window);
        break;
    case IdSetStart:
        if (g_selected < 0) {
            showError("Select a state on the canvas first.");
            break;
        }
        g_automaton.startState = g_selected;
        updateSelectedStateLabel();
        InvalidateRect(window, nullptr, FALSE);
        break;
    case IdToggleAccept:
        if (g_selected < 0) {
            showError("Select a state on the canvas first.");
            break;
        }
        g_automaton.states[static_cast<std::size_t>(g_selected)].accepting =
            !g_automaton.states[static_cast<std::size_t>(g_selected)].accepting;
        updateSelectedStateLabel();
        invalidateCanvas(window);
        break;
    case IdDeleteState:
        deleteSelectedObject();
        break;
    case IdRenameState:
        renameSelectedState();
        break;
    case IdApplyTransition:
        applyTransitionEdit();
        break;
    case IdConfigureLba:
        setPanToolActive(false);
        g_placingState = false;
        g_addingTransition = false;
        g_transitionFrom = -1;
        SetWindowTextA(g_toolbar.placeState, "Place State");
        SetWindowTextA(g_toolbar.addTransition, "Add Transition");
        setSidebar(window, SidebarMode::Configuration);
        SetFocus(window);
        invalidateCanvas(window);
        break;
    case IdApplyConfiguration:
        applyLbaConfiguration();
        break;
    case IdRun:
        runSimulation();
        break;
    case IdSave:
        saveAutomaton();
        break;
    case IdLoad:
        loadAutomaton();
        break;
    case IdCloseSidebar:
        setSidebar(window, SidebarMode::Hidden);
        break;
    }
}

LRESULT CALLBACK windowProcedure(HWND window, UINT message, WPARAM wParam,
                                 LPARAM lParam) {
    switch (message) {
    case WM_CREATE:
        g_window = window;
        initializeDarkTheme();
        g_toolbar = createToolbar(window);
        g_sidebar = createSidebar(window);
        layoutToolbar(window, g_toolbar);
        layoutSidebar(window, g_sidebar, sidebarVisible());
        refreshStateCombos();
        return 0;
    case WM_SIZE:
        if (wParam == SIZE_MINIMIZED) {
            releaseCanvasBuffer();
            return 0;
        }
        layoutToolbar(window, g_toolbar);
        layoutSidebar(window, g_sidebar, sidebarVisible());
        InvalidateRect(window, nullptr, TRUE);
        return 0;
    case WM_GETMINMAXINFO: {
        auto* info = reinterpret_cast<MINMAXINFO*>(lParam);
        info->ptMinTrackSize.x = 900;
        info->ptMinTrackSize.y = 680;
        return 0;
    }
    case WM_MOUSEWHEEL: {
        POINT cursor{GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam)};
        ScreenToClient(window, &cursor);
        if (cursor.y >= kToolbarHeight && cursor.x < canvasWidth(window)) {
            zoomCanvasAtCursor(window, cursor, GET_WHEEL_DELTA_WPARAM(wParam));
        }
        return 0;
    }
    case WM_MBUTTONDOWN: {
        const int x = GET_X_LPARAM(lParam);
        const int y = GET_Y_LPARAM(lParam);
        if (y < kToolbarHeight || y >= canvasBottom(window) ||
            x < 0 || x >= canvasWidth(window)) {
            return 0;
        }
        g_panningCanvas = true;
        g_panStartCursor = {x, y};
        g_panStartScrollX = g_scrollX;
        g_panStartScrollY = g_scrollY;
        g_panButtonMask = MK_MBUTTON;
        SetCapture(window);
        return 0;
    }
    case WM_LBUTTONDOWN: {
        const int x = GET_X_LPARAM(lParam);
        const int y = GET_Y_LPARAM(lParam);
        if (y < kToolbarHeight || x >= canvasWidth(window)) {
            return 0;
        }
        if (g_panToolActive) {
            g_panningCanvas = true;
            g_panStartCursor = {x, y};
            g_panStartScrollX = g_scrollX;
            g_panStartScrollY = g_scrollY;
            g_panButtonMask = MK_LBUTTON;
            SetCapture(window);
            return 0;
        }
        const POINT world = canvasPointToWorld(x, y);
        if (g_placingState) {
            if (addStateAt(world.x, world.y)) {
                SetWindowTextA(g_toolbar.placeState, "Place State");
            }
            return 0;
        }
        if (g_addingTransition) {
            g_transitionFrom = stateAt(world.x, world.y);
            g_transitionCursor = {x, y};
            if (g_transitionFrom >= 0) {
                SetCapture(window);
                invalidateCanvas(window);
            }
            return 0;
        }

        g_dragged = -1;
        const int clickedTransition = transitionAt(world.x, world.y);
        if (clickedTransition >= 0) {
            g_selected = -1;
            g_selectedTransition = clickedTransition;
        } else {
            g_selected = stateAt(world.x, world.y);
            g_selectedTransition = -1;
            if (g_selected >= 0) {
                const auto& state =
                    g_automaton.states[static_cast<std::size_t>(g_selected)];
                g_dragged = g_selected;
                g_dragOffsetX = state.x - world.x;
                g_dragOffsetY = state.y - world.y;
                SetCapture(window);
            }
        }
        updateSelectedStateLabel();
        invalidateCanvas(window);
        return 0;
    }
    case WM_MOUSEMOVE:
        if (g_panningCanvas && (wParam & g_panButtonMask) != 0) {
            const int deltaX = g_panStartCursor.x - GET_X_LPARAM(lParam);
            const int deltaY = g_panStartCursor.y - GET_Y_LPARAM(lParam);
            g_scrollX = g_panStartScrollX +
                        static_cast<int>(std::lround(deltaX / g_zoom));
            g_scrollY = g_panStartScrollY +
                        static_cast<int>(std::lround(deltaY / g_zoom));
            updateCanvasPanBounds(window);
            invalidateCanvas(window);
            return 0;
        }
        if (g_addingTransition && g_transitionFrom >= 0 &&
            (wParam & MK_LBUTTON) != 0) {
            g_transitionCursor = {GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam)};
            invalidateCanvas(window);
            return 0;
        }
        if (g_dragged >= 0 && (wParam & MK_LBUTTON) != 0 &&
            static_cast<std::size_t>(g_dragged) < g_automaton.states.size()) {
            const POINT world = canvasPointToWorld(GET_X_LPARAM(lParam),
                                                   GET_Y_LPARAM(lParam));
            auto& state = g_automaton.states[static_cast<std::size_t>(g_dragged)];
            state.x = std::max(kStateRadius + 8,
                               static_cast<int>(world.x) + g_dragOffsetX);
            state.y = std::max(kToolbarHeight + kStateRadius + 8,
                               static_cast<int>(world.y) + g_dragOffsetY);
            updateCanvasPanBounds(window);
            invalidateCanvas(window);
        }
        return 0;
    case WM_MBUTTONUP:
        if (g_panningCanvas && g_panButtonMask == MK_MBUTTON) {
            g_panningCanvas = false;
            g_panButtonMask = 0;
            ReleaseCapture();
        }
        return 0;
    case WM_LBUTTONDBLCLK: {
        const int x = GET_X_LPARAM(lParam);
        const int y = GET_Y_LPARAM(lParam);
        if (y < kToolbarHeight || x >= canvasWidth(window)) {
            return 0;
        }
        const POINT world = canvasPointToWorld(x, y);
        const int state = stateAt(world.x, world.y);
        if (state >= 0) {
            showStateProperties(window, state);
        } else {
            showTransitionProperties(window, transitionAt(world.x, world.y));
        }
        return 0;
    }
    case WM_LBUTTONUP:
        if (g_panningCanvas && g_panButtonMask == MK_LBUTTON) {
            g_panningCanvas = false;
            g_panButtonMask = 0;
            ReleaseCapture();
            return 0;
        }
        if (g_addingTransition && g_transitionFrom >= 0) {
            const POINT world = canvasPointToWorld(
                GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam));
            const int destination = stateAt(world.x, world.y);
            const int source = g_transitionFrom;
            g_transitionFrom = -1;
            g_addingTransition = false;
            SetWindowTextA(g_toolbar.addTransition, "Add Transition");
            if (destination >= 0) {
                addTransition(source, destination);
            }
            ReleaseCapture();
            invalidateCanvas(window);
            return 0;
        }
        if (g_dragged >= 0) {
            g_dragged = -1;
            ReleaseCapture();
        }
        return 0;
    case WM_CAPTURECHANGED:
        g_dragged = -1;
        g_transitionFrom = -1;
        return 0;
    case WM_COMMAND:
        if (HIWORD(wParam) == BN_CLICKED || HIWORD(wParam) == 0) {
            handleCommand(window, LOWORD(wParam));
        }
        return 0;
    case WM_CTLCOLORSTATIC:
    case WM_CTLCOLOREDIT:
    case WM_CTLCOLORLISTBOX:
    case WM_CTLCOLORBTN:
    case WM_CTLCOLORSCROLLBAR:
        return reinterpret_cast<LRESULT>(
            colorDarkControl(reinterpret_cast<HDC>(wParam), message));
    case WM_DRAWITEM: {
        const auto* item = reinterpret_cast<const DRAWITEMSTRUCT*>(lParam);
        if (item != nullptr && item->CtlType == ODT_BUTTON) {
            drawDarkButton(*item);
            return TRUE;
        }
        return FALSE;
    }
    case WM_ERASEBKGND:
        return 1;
    case WM_PAINT:
        paintCanvas(window);
        return 0;
    case WM_DESTROY:
        releaseCanvasBuffer();
        shutdownDarkTheme();
        PostQuitMessage(0);
        return 0;
    default:
        return DefWindowProcA(window, message, wParam, lParam);
    }
}

} // namespace

int runGui(HINSTANCE instance, int showCommand) {
    WNDCLASSEXA windowClass{};
    windowClass.cbSize = sizeof(windowClass);
    windowClass.style = CS_HREDRAW | CS_VREDRAW | CS_DBLCLKS;
    windowClass.lpfnWndProc = windowProcedure;
    windowClass.hInstance = instance;
    windowClass.hCursor = LoadCursorA(nullptr, IDC_ARROW);
    windowClass.hIcon = LoadIconA(instance, MAKEINTRESOURCEA(IDI_APP_ICON));
    windowClass.hIconSm = windowClass.hIcon;
    windowClass.hbrBackground = reinterpret_cast<HBRUSH>(COLOR_WINDOW + 1);
    windowClass.lpszClassName = kWindowClass;
    if (!RegisterClassExA(&windowClass)) {
        MessageBoxA(nullptr, "Could not register the application window.",
                    "CFLAP++", MB_OK | MB_ICONERROR);
        return 1;
    }

    HWND window = CreateWindowExA(
        0, kWindowClass, "CFLAP++ - LBA Simulator",
        WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT, 1180, 790,
        nullptr, nullptr, instance, nullptr);
    if (window == nullptr) {
        MessageBoxA(nullptr, "Could not create the application window.",
                    "CFLAP++", MB_OK | MB_ICONERROR);
        return 1;
    }

    applyDarkTitleBar(window);
    ShowWindow(window, showCommand);
    UpdateWindow(window);
    MSG message{};
    while (GetMessageA(&message, nullptr, 0, 0) > 0) {
        TranslateMessage(&message);
        DispatchMessageA(&message);
    }
    return static_cast<int>(message.wParam);
}

} // namespace cflap::ui
