#pragma once

#include "cflap/model.h"

#include <windows.h>
#include <wtypes.h>

namespace cflap::ui {

inline constexpr int kSidebarWidth = 340;
inline constexpr int kToolbarHeight = 76;
inline constexpr int kStateRadius = 29;

void paintDiagram(HDC dc, const RECT& client, const LbaAutomaton& automaton,
                  int selectedState, int selectedTransition, bool placingState,
                  bool addingTransition, int transitionFrom,
                  POINT transitionCursor, bool sidebarVisible,
                  int scrollX, int scrollY, double zoom);

} // namespace cflap::ui
