#pragma once

#include "cflap/model.h"

#include <cstdint>
#include <optional>
#include <string>
#include <string_view>

namespace cflap {

std::optional<std::uint64_t> parseNumberedStateName(std::string_view name);
std::uint64_t inferNextStateId(const LbaAutomaton& automaton);
std::uint64_t synchronizeNextStateId(LbaAutomaton& automaton);
std::optional<std::string> suggestNextStateName(LbaAutomaton& automaton);
void recordCreatedStateName(LbaAutomaton& automaton, std::string_view name);

} // namespace cflap
