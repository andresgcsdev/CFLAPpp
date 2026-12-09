#pragma once

#include "cflap/model.h"

#include <cstddef>
#include <string>
#include <vector>

namespace cflap {

struct LbaSimulationResult {
    bool accepted = false;
    bool limitReached = false;
    std::size_t exploredConfigurations = 0;
    std::string error;
    std::vector<LbaConfiguration> path;
};

inline constexpr std::size_t kConfigurationLimit = 250'000;

LbaSimulationResult simulateLba(const LbaAutomaton& automaton,
                                const std::string& input);

} // namespace cflap
