#pragma once

#include "cflap/model.h"

#include <cstdint>
#include <optional>
#include <string>
#include <string_view>

namespace cflap {

/// Parses names of the exact form q followed by an unsigned decimal integer.
std::optional<std::uint64_t> parseNumberedStateName(std::string_view name);
/// Infers a monotonic next ID from the stored counter, state count, and names.
std::uint64_t inferNextStateId(const LbaAutomaton& automaton);
/// Stores the inferred next ID back into the automaton.
std::uint64_t synchronizeNextStateId(LbaAutomaton& automaton);
/// Returns and records the next unused q-name, or nullopt on ID exhaustion.
std::optional<std::string> suggestNextStateName(LbaAutomaton& automaton);
/// Advances the counter for a chosen name; call before appending the new state.
void recordCreatedStateName(LbaAutomaton& automaton, std::string_view name);

} // namespace cflap
