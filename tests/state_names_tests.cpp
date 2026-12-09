#include "test_support.h"

#include "cflap/state_names.h"

#include <limits>

using namespace cflap;

namespace {

void startsWithZeroAndAdvancesForEachCreatedState() {
    LbaAutomaton machine;
    require(suggestNextStateName(machine) == "q0",
            "an empty automaton should suggest q0");

    recordCreatedStateName(machine, "q0");
    machine.states.push_back({"q0"});
    require(suggestNextStateName(machine) == "q1",
            "after creating q0 the next suggestion should be q1");

    recordCreatedStateName(machine, "q1");
    machine.states.push_back({"q1"});
    machine.states.erase(machine.states.begin());
    require(suggestNextStateName(machine) == "q2",
            "deleting an earlier state must not reuse its number");
}

void skipsNumbersAlreadyUsedByCustomOrLoadedNames() {
    auto machine = machineWithStates({{"alpha"}, {"q5"}}, 0, "a");
    require(suggestNextStateName(machine) == "q6",
            "the tracker should continue after the largest numbered state");

    recordCreatedStateName(machine, "q20");
    machine.states.push_back({"q20"});
    require(suggestNextStateName(machine) == "q21",
            "manually assigning a higher q-number should advance the tracker");
}

void observesRenamedStateNumbers() {
    auto machine = machineWithStates({{"q0"}}, 0, "a");
    machine.states[0].name = "q12";
    require(suggestNextStateName(machine) == "q13",
            "renamed numbered states should move the suggestion forward");
}

void parsesOnlyCompleteNumberedStateNames() {
    require(parseNumberedStateName("q23") == 23,
            "numbered state names should expose their numeric suffix");
    require(parseNumberedStateName("q000") == 0,
            "leading zeroes should not change the parsed number");
    require(!parseNumberedStateName("q"), "a missing suffix should not parse");
    require(!parseNumberedStateName("q2tail"),
            "a partly numeric suffix should not parse");
    require(!parseNumberedStateName("Q2"),
            "state-number prefixes should remain case-sensitive");
    require(!parseNumberedStateName("q18446744073709551616"),
            "overflowing suffixes should not parse");
}

void reportsExhaustionWithoutWrappingTheCounter() {
    LbaAutomaton machine;
    machine.states.push_back({"q" +
        std::to_string(std::numeric_limits<std::uint64_t>::max())});
    machine.nextStateId = std::numeric_limits<std::uint64_t>::max();
    require(!suggestNextStateName(machine),
            "the tracker should not wrap and reuse q0 after exhaustion");
}

} // namespace

void addStateNameTests(std::vector<TestCase>& tests) {
    tests.insert(tests.end(), {
        {"default state numbering", startsWithZeroAndAdvancesForEachCreatedState},
        {"numbering after custom state names", skipsNumbersAlreadyUsedByCustomOrLoadedNames},
        {"numbering after rename", observesRenamedStateNumbers},
        {"state-number parser", parsesOnlyCompleteNumberedStateNames},
        {"state-number exhaustion", reportsExhaustionWithoutWrappingTheCounter},
    });
}
