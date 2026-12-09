#include "cflap/state_names.h"

#include <algorithm>
#include <charconv>
#include <limits>
#include <string>
#include <system_error>

namespace cflap {

std::optional<std::uint64_t> parseNumberedStateName(std::string_view name) {
    if (name.size() < 2 || name.front() != 'q') {
        return std::nullopt;
    }

    std::uint64_t number = 0;
    const char* const begin = name.data() + 1;
    const char* const end = name.data() + name.size();
    const auto [position, error] = std::from_chars(begin, end, number);
    if (error != std::errc{} || position != end) {
        return std::nullopt;
    }
    return number;
}

std::uint64_t inferNextStateId(const LbaAutomaton& automaton) {
    std::uint64_t nextStateId = std::max(
        automaton.nextStateId, static_cast<std::uint64_t>(automaton.states.size()));
    for (const auto& state : automaton.states) {
        const auto suffix = parseNumberedStateName(state.name);
        if (!suffix) {
            continue;
        }
        const std::uint64_t afterSuffix =
            *suffix == std::numeric_limits<std::uint64_t>::max()
                ? *suffix
                : *suffix + 1;
        nextStateId = std::max(nextStateId, afterSuffix);
    }
    return nextStateId;
}

std::uint64_t synchronizeNextStateId(LbaAutomaton& automaton) {
    automaton.nextStateId = inferNextStateId(automaton);
    return automaton.nextStateId;
}

std::optional<std::string> suggestNextStateName(LbaAutomaton& automaton) {
    std::uint64_t candidate = synchronizeNextStateId(automaton);
    for (;;) {
        std::string name = "q" + std::to_string(candidate);
        const bool exists = std::any_of(
            automaton.states.begin(), automaton.states.end(),
            [&name](const LbaState& state) { return state.name == name; });
        if (!exists) {
            automaton.nextStateId = candidate;
            return name;
        }
        if (candidate == std::numeric_limits<std::uint64_t>::max()) {
            return std::nullopt;
        }
        ++candidate;
    }
}

void recordCreatedStateName(LbaAutomaton& automaton, std::string_view name) {
    std::uint64_t next = synchronizeNextStateId(automaton);
    if (next != std::numeric_limits<std::uint64_t>::max()) {
        ++next;
    }
    if (const auto suffix = parseNumberedStateName(name)) {
        const std::uint64_t afterSuffix =
            *suffix == std::numeric_limits<std::uint64_t>::max()
                ? *suffix
                : *suffix + 1;
        next = std::max(next, afterSuffix);
    }
    automaton.nextStateId = next;
}

} // namespace cflap
