#include "test_support.h"

#include "cflap/simulator.h"

#include <string>

using namespace cflap;

namespace {

void acceptsAValidComputationAndReturnsTheTrace() {
    auto machine = machineWithStates({{"q0"}, {"q1", 0, 0, true}}, 0, "a");
    machine.transitions.push_back({0, 1, 'a', 'a', 'S'});

    const auto result = simulateLba(machine, "a");
    require(result.accepted, "an accepting transition should accept");
    require(result.path.size() == 2, "the trace should include both configurations");
    require(result.path[0] == LbaConfiguration{0, "a", 0},
            "the trace should begin at the initial configuration");
    require(result.path[1] == LbaConfiguration{1, "a", 0},
            "the trace should end at the accepting configuration");
    require(result.exploredConfigurations == 2,
            "the explored count should include both configurations");
}

void acceptsImmediatelyWhenTheStartStateIsFinal() {
    auto machine = machineWithStates({{"q0", 0, 0, true}}, 0, "a");
    const auto result = simulateLba(machine, "");

    require(result.accepted, "a final start state should accept epsilon");
    require(result.path.size() == 1, "immediate acceptance should have one step");
    require(result.path.front() == LbaConfiguration{0, "_", 0},
            "epsilon input should start on one blank tape cell");
}

void acceptsEpsilonThroughABlankSymbolTransition() {
    auto machine = machineWithStates({{"q0"}, {"qf", 0, 0, true}}, 0, "a");
    machine.transitions.push_back({0, 1, '_', 'a', 'S'});

    const auto result = simulateLba(machine, "");
    require(result.accepted, "epsilon input should be able to read its blank cell");
    require(result.path.size() == 2, "the blank transition should be in the trace");
    require(result.path.back().tape == "a",
            "the blank cell should be writable on epsilon input");
}

void appliesWritesAndHeadMovesWithoutChangingTapeLength() {
    auto machine = machineWithStates({{"q0"}, {"q1"}, {"qf", 0, 0, true}},
                                     0, "ab");
    machine.transitions = {
        {0, 1, 'a', 'b', 'R'},
        {1, 2, 'b', 'a', 'L'},
    };

    const auto result = simulateLba(machine, "ab");
    require(result.accepted, "the two-step computation should accept");
    require(result.path.size() == 3, "the trace should contain both transitions");
    require(result.path[1] == LbaConfiguration{1, "bb", 1},
            "the first transition should write and move right");
    require(result.path[2] == LbaConfiguration{2, "ba", 0},
            "the second transition should write and move left");
    for (const auto& step : result.path) {
        require(step.tape.size() == 2, "the LBA tape must keep its input length");
    }
}

void exploresNondeterministicBranchesUntilOneAccepts() {
    auto machine = machineWithStates(
        {{"q0"}, {"dead"}, {"qf", 0, 0, true}}, 0, "a");
    machine.transitions = {
        {0, 1, 'a', 'a', 'S'},
        {0, 2, 'a', 'a', 'S'},
    };

    const auto result = simulateLba(machine, "a");
    require(result.accepted, "one accepting nondeterministic branch should suffice");
    require(result.path.back().state == 2,
            "the trace should identify the accepting branch");
}

void findsAcceptanceEvenWhenAnotherBranchLoops() {
    auto machine = machineWithStates({{"q0"}, {"qf", 0, 0, true}}, 0, "a");
    machine.transitions = {
        {0, 0, 'a', 'a', 'S'},
        {0, 1, 'a', 'a', 'S'},
    };

    const auto result = simulateLba(machine, "a");
    require(result.accepted,
            "a looping branch must not hide another branch that accepts");
    require(result.path.size() == 2, "the returned trace should be the accepting branch");
}

void rejectsWhenNoTransitionMatches() {
    auto machine = machineWithStates({{"q0"}}, 0, "a");
    const auto result = simulateLba(machine, "a");

    require(!result.accepted && !result.limitReached,
            "a non-final state with no matching transition should reject");
    require(result.error.empty(), "ordinary rejection should not be a simulator error");
    require(result.exploredConfigurations == 1,
            "only the initial configuration should be explored");
    require(result.path.empty(), "rejection should not return an accepting trace");
}

void rejectsWhenAllBranchesEndInNonFinalStates() {
    auto machine = machineWithStates({{"q0"}, {"q1"}}, 0, "a");
    machine.transitions.push_back({0, 1, 'a', 'a', 'S'});
    const auto result = simulateLba(machine, "a");

    require(!result.accepted && !result.limitReached,
            "a finite computation ending in non-final states should reject");
    require(result.exploredConfigurations == 2,
            "both configurations should be explored before rejection");
}

void blocksMovesPastTheLeftTapeBoundary() {
    auto machine = machineWithStates({{"q0"}, {"qf", 0, 0, true}}, 0, "a");
    machine.transitions.push_back({0, 1, 'a', 'a', 'L'});
    const auto result = simulateLba(machine, "a");

    require(!result.accepted && !result.limitReached,
            "moving left from the first input cell must block that branch");
    require(result.exploredConfigurations == 1,
            "an out-of-bounds move must not create another configuration");
}

void blocksMovesPastTheRightTapeBoundary() {
    auto machine = machineWithStates({{"q0"}, {"q1"}, {"qf", 0, 0, true}},
                                     0, "ab");
    machine.transitions = {
        {0, 1, 'a', 'a', 'R'},
        {1, 2, 'b', 'b', 'R'},
    };
    const auto result = simulateLba(machine, "ab");

    require(!result.accepted && !result.limitReached,
            "moving right from the last input cell must block that branch");
    require(result.exploredConfigurations == 2,
            "the configuration beyond the last cell must not be explored");
}

void distinguishesConfigurationsByHeadPosition() {
    auto machine = machineWithStates({{"q0"}}, 0, "a");
    machine.transitions.push_back({0, 0, 'a', 'a', 'R'});
    const auto result = simulateLba(machine, "aa");

    require(!result.accepted && !result.limitReached,
            "a head move to another cell should be explored before the edge blocks");
    require(result.exploredConfigurations == 2,
            "configurations with the same state and tape but different heads differ");
}

void terminatesRepeatedConfigurationsAsARejectingLoop() {
    auto machine = machineWithStates({{"q0"}}, 0, "a");
    machine.transitions.push_back({0, 0, 'a', 'a', 'S'});
    const auto result = simulateLba(machine, "a");

    require(!result.accepted && !result.limitReached,
            "a repeated non-final configuration should terminate as rejection");
    require(result.exploredConfigurations == 1,
            "the repeated configuration should not be queued twice");
}

void haltsAtTheFirstAcceptingConfiguration() {
    auto machine = machineWithStates(
        {{"q0", 0, 0, true}, {"q1", 0, 0, true}}, 0, "a");
    machine.transitions.push_back({0, 1, 'a', 'a', 'S'});

    const auto result = simulateLba(machine, "a");
    require(result.accepted, "the initial accepting state should accept");
    require(result.path.size() == 1 && result.path.front().state == 0,
            "an accepting state should halt without taking outgoing transitions");
    require(result.exploredConfigurations == 1,
            "a halting accepting configuration should not expand successors");
}

void deduplicatesEquivalentNondeterministicSuccessors() {
    auto machine = machineWithStates(
        {{"q0"}, {"q1"}, {"qf", 0, 0, true}}, 0, "a");
    machine.transitions = {
        {0, 1, 'a', 'a', 'S'},
        {0, 1, 'a', 'a', 'S'},
        {1, 2, 'a', 'a', 'S'},
    };

    const auto result = simulateLba(machine, "a");
    require(result.accepted, "the remaining unique branch should accept");
    require(result.exploredConfigurations == 3,
            "identical state, tape, and head configurations should be explored once");
}

void returnsTheShortestAcceptingNondeterministicTrace() {
    auto machine = machineWithStates(
        {{"q0"}, {"long"}, {"qf", 0, 0, true}}, 0, "a");
    machine.transitions = {
        {0, 1, 'a', 'a', 'S'},
        {0, 2, 'a', 'a', 'S'},
        {1, 2, 'a', 'a', 'S'},
    };

    const auto result = simulateLba(machine, "a");
    require(result.accepted, "one branch should reach the accepting state");
    require(result.path.size() == 2 && result.path.back().state == 2,
            "breadth-first search should return the shortest accepting trace");
}

void preservesTheTapeChosenByTheAcceptingBranch() {
    auto machine = machineWithStates(
        {{"q0"}, {"dead"}, {"qf", 0, 0, true}}, 0, "a");
    machine.transitions = {
        {0, 1, 'a', 'a', 'S'},
        {0, 2, 'a', 'b', 'S'},
    };

    const auto result = simulateLba(machine, "a");
    require(result.accepted, "the branch that reaches the final state should accept");
    require(result.path.back().tape == "b",
            "the accepting trace should preserve that branch's tape write");
}

void reportsInputSymbolsOutsideTheInputAlphabet() {
    auto machine = machineWithStates({{"q0"}}, 0, "a");
    const auto result = simulateLba(machine, "b");

    require(!result.error.empty(), "an out-of-alphabet input should report an error");
    require(result.exploredConfigurations == 0,
            "invalid input must not begin the search");
}

void reportsAnEmptyInputAlphabet() {
    auto machine = machineWithStates({{"q0"}}, 0, "");
    const auto result = simulateLba(machine, "");
    require(!result.error.empty(), "an empty input alphabet should report an error");
}

void reportsMissingOrOutOfRangeStartStates() {
    auto missing = machineWithStates({{"q0"}}, -1, "a");
    require(!simulateLba(missing, "a").error.empty(),
            "a missing start state should report an error");

    auto outOfRange = machineWithStates({{"q0"}}, 1, "a");
    require(!simulateLba(outOfRange, "a").error.empty(),
            "an out-of-range start state should report an error");

    LbaAutomaton noStates;
    require(!simulateLba(noStates, "").error.empty(),
            "a machine without states should report an error");
}

void reportsWhenTheConfigurationSafetyLimitIsReached() {
    auto machine = machineWithStates({{"q0"}}, 0, "a");
    for (const char read : {'a', 'b'}) {
        for (const char write : {'a', 'b'}) {
            machine.transitions.push_back({0, 0, read, write, 'R'});
        }
    }
    const auto result = simulateLba(machine, std::string(18, 'a'));

    require(!result.accepted && result.limitReached,
            "large searches should stop with an inconclusive safety-limit result");
    require(result.exploredConfigurations == kConfigurationLimit,
            "the safety limit should report its exact configuration count");
}

} // namespace

void addSimulatorTests(std::vector<TestCase>& tests) {
    tests.insert(tests.end(), {
        {"accepting trace", acceptsAValidComputationAndReturnsTheTrace},
        {"initial epsilon acceptance", acceptsImmediatelyWhenTheStartStateIsFinal},
        {"epsilon blank transition", acceptsEpsilonThroughABlankSymbolTransition},
        {"tape writes and head moves", appliesWritesAndHeadMovesWithoutChangingTapeLength},
        {"nondeterministic acceptance", exploresNondeterministicBranchesUntilOneAccepts},
        {"acceptance beside a looping branch", findsAcceptanceEvenWhenAnotherBranchLoops},
        {"dead-end rejection", rejectsWhenNoTransitionMatches},
        {"non-final branch rejection", rejectsWhenAllBranchesEndInNonFinalStates},
        {"left tape boundary", blocksMovesPastTheLeftTapeBoundary},
        {"right tape boundary", blocksMovesPastTheRightTapeBoundary},
        {"head position in configuration identity", distinguishesConfigurationsByHeadPosition},
        {"repeated configuration loop", terminatesRepeatedConfigurationsAsARejectingLoop},
        {"accepting-state halt", haltsAtTheFirstAcceptingConfiguration},
        {"duplicate successor elimination", deduplicatesEquivalentNondeterministicSuccessors},
        {"shortest accepting trace", returnsTheShortestAcceptingNondeterministicTrace},
        {"branch-local tape writes", preservesTheTapeChosenByTheAcceptingBranch},
        {"input alphabet validation", reportsInputSymbolsOutsideTheInputAlphabet},
        {"empty input alphabet validation", reportsAnEmptyInputAlphabet},
        {"start state validation", reportsMissingOrOutOfRangeStartStates},
        {"configuration safety limit", reportsWhenTheConfigurationSafetyLimitIsReached},
    });
}
