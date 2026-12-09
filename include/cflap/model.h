#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace cflap {

/// A graph node; x and y are canvas coordinates.
struct LbaState {
    std::string name;
    int x = 0;
    int y = 0;
    bool accepting = false;
};

/// A nondeterministic rule that reads, writes, then moves the tape head.
struct LbaTransition {
    int from = -1;
    int to = -1;
    char read = '\0';
    char write = '\0';
    char move = 'S';
};

/// One simulator configuration. head is an index into tape.
struct LbaConfiguration {
    int state = -1;
    std::string tape;
    std::size_t head = 0;

    bool operator==(const LbaConfiguration&) const = default;
};

/// The complete editable LBA; startState is -1 while no start is selected.
struct LbaAutomaton {
    std::vector<LbaState> states;
    std::vector<LbaTransition> transitions;
    int startState = -1;
    std::string inputAlphabet = "ab";
    char blankSymbol = '_';
    std::uint64_t nextStateId = 0;
};

} // namespace cflap
