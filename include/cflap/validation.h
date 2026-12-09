#pragma once

#include "cflap/model.h"

#include <string>

namespace cflap {

/// Checks model structure and visible symbols, but allows empty drafts without
/// a start state or input alphabet. The simulator additionally requires at
/// least one state, a valid start state, and a non-empty input alphabet.
bool validateAutomaton(const LbaAutomaton& automaton, std::string& error);

} // namespace cflap
