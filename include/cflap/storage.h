#pragma once

#include "cflap/model.h"

#include <string>

namespace cflap {

bool saveAutomatonFile(const std::string& path, const LbaAutomaton& automaton,
                       std::string& error);
bool loadAutomatonFile(const std::string& path, LbaAutomaton& automaton,
                       std::string& error);

} // namespace cflap
