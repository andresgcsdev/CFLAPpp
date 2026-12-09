#pragma once

#include "cflap/model.h"

#include <cstddef>
#include <string>
#include <vector>

namespace cflap {

/// Result of a bounded nondeterministic search.
struct LbaSimulationResult {
    bool accepted = false;
    bool limitReached = false;
    /// Number of unique configurations examined, including the initial one.
    std::size_t exploredConfigurations = 0;
    /// Empty for ordinary accept/reject outcomes; set for invalid input/models.
    std::string error;
    /// An accepting branch from its initial configuration through acceptance.
    std::vector<LbaConfiguration> path;
};

inline constexpr std::size_t kConfigurationLimit = 250'000;

/// Simulates an LBA over max(1, input.size()) tape cells.
///
/// The search is breadth-first: any accepting branch accepts, and the returned
/// trace is a shortest accepting trace. Moves beyond either tape boundary block
/// that branch. An empty input begins on one blank cell.
LbaSimulationResult simulateLba(const LbaAutomaton& automaton,
                                const std::string& input);

} // namespace cflap
