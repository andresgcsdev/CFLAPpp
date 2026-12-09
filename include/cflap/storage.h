#pragma once

#include "cflap/model.h"

#include <string>

namespace cflap {

/// Saves a validated automaton in the versioned CFLAP_LBA text format.
bool saveAutomatonFile(const std::string& path, const LbaAutomaton& automaton,
                       std::string& error);
/// Loads into a temporary model and only replaces automaton after full success.
/// Version-one files are accepted and their state-name counter is inferred.
bool loadAutomatonFile(const std::string& path, LbaAutomaton& automaton,
                       std::string& error);

} // namespace cflap
