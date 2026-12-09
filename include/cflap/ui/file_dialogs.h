#pragma once

#include "cflap/model.h"

#include <windows.h>

#include <string>

namespace cflap::ui {

bool saveAutomatonDialog(HWND owner, const LbaAutomaton& automaton,
                         std::string& error);
bool loadAutomatonDialog(HWND owner, LbaAutomaton& automaton,
                         std::string& error);

} // namespace cflap::ui
