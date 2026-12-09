#pragma once

#include "cflap/model.h"

#include <string>

namespace cflap {

bool validateAutomaton(const LbaAutomaton& automaton, std::string& error);

} // namespace cflap
