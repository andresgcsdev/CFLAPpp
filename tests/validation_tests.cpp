#include "test_support.h"

#include "cflap/validation.h"

using namespace cflap;

namespace {

void requireInvalid(const LbaAutomaton& machine, const char* message) {
    std::string error;
    require(!validateAutomaton(machine, error), message);
    require(!error.empty(), "invalid automata should explain the validation failure");
}

void validatesStateNamesAndUniqueness() {
    requireInvalid(machineWithStates({{"q0"}, {"q0"}}),
                   "duplicate state names should be invalid");
    requireInvalid(machineWithStates({{""}}),
                   "empty state names should be invalid");
    requireInvalid(machineWithStates({{"state name"}}),
                   "state names containing spaces should be invalid");
    requireInvalid(machineWithStates({{"q0"}}, -2),
                   "start-state values below -1 should be invalid");
    requireInvalid(machineWithStates({{"q0"}}, 1),
                   "out-of-range start-state indexes should be invalid");
}

void validatesTransitionReferencesSymbolsAndMoves() {
    auto invalidSource = machineWithStates({{"q0"}});
    invalidSource.transitions.push_back({-1, 0, 'a', 'a', 'S'});
    requireInvalid(invalidSource, "a negative transition source should be invalid");

    auto invalidDestination = machineWithStates({{"q0"}});
    invalidDestination.transitions.push_back({0, 1, 'a', 'a', 'S'});
    requireInvalid(invalidDestination,
                   "an out-of-range transition destination should be invalid");

    auto nullSymbol = machineWithStates({{"q0"}});
    nullSymbol.transitions.push_back({0, 0, '\0', 'a', 'S'});
    requireInvalid(nullSymbol, "a null transition symbol should be invalid");

    auto whitespaceSymbol = machineWithStates({{"q0"}});
    whitespaceSymbol.transitions.push_back({0, 0, ' ', 'a', 'S'});
    requireInvalid(whitespaceSymbol,
                   "a whitespace transition symbol should be invalid");

    auto controlSymbol = machineWithStates({{"q0"}});
    controlSymbol.transitions.push_back({0, 0, '\x01', 'a', 'S'});
    requireInvalid(controlSymbol,
                   "a non-visible transition symbol should be invalid");

    auto invalidMove = machineWithStates({{"q0"}});
    invalidMove.transitions.push_back({0, 0, 'a', 'a', 'X'});
    requireInvalid(invalidMove, "a move other than L, R, or S should be invalid");
}

void validatesBlankAndInputAlphabetCharacters() {
    requireInvalid(machineWithStates({{"q0"}}, 0, "a", ' '),
                   "a whitespace blank symbol should be invalid");
    requireInvalid(machineWithStates({{"q0"}}, 0, "a", '\x01'),
                   "a non-visible blank symbol should be invalid");
    requireInvalid(machineWithStates({{"q0"}}, 0, "a b"),
                   "whitespace in the input alphabet should be invalid");
    requireInvalid(machineWithStates({{"q0"}}, 0, std::string(1, '\x01')),
                   "a non-visible input symbol should be invalid");
}

void allowsIncompleteButStructurallySoundEditorModels() {
    auto machine = machineWithStates({{"q0"}}, -1, "ab");
    std::string error;
    require(validateAutomaton(machine, error),
            "an editor draft without a selected start state is structurally valid");
    require(error.empty(), "successful validation should clear the error");
}

void allowsAnEmptyEditorDraftAndEverySupportedMove() {
    LbaAutomaton emptyDraft;
    std::string error = "previous failure";
    require(validateAutomaton(emptyDraft, error),
            "an empty draft should be structurally valid before editing");
    require(error.empty(), "successful validation should clear stale errors");

    auto machine = machineWithStates({{"q0"}});
    machine.transitions = {
        {0, 0, 'a', 'a', 'L'},
        {0, 0, 'a', 'a', 'R'},
        {0, 0, 'a', 'a', 'S'},
    };
    require(validateAutomaton(machine, error),
            "left, right, and stationary moves should all be valid");
}

void permitsDuplicateTransitionsAsNondeterministicChoices() {
    auto machine = machineWithStates({{"q0"}});
    machine.transitions = {
        {0, 0, 'a', 'a', 'S'},
        {0, 0, 'a', 'a', 'S'},
    };

    std::string error;
    require(validateAutomaton(machine, error),
            "duplicate transition rules should remain valid nondeterministic choices");
}

} // namespace

void addValidationTests(std::vector<TestCase>& tests) {
    tests.insert(tests.end(), {
        {"state and start-index validation", validatesStateNamesAndUniqueness},
        {"transition validation", validatesTransitionReferencesSymbolsAndMoves},
        {"visible-symbol validation", validatesBlankAndInputAlphabetCharacters},
        {"incomplete editor model validation", allowsIncompleteButStructurallySoundEditorModels},
        {"empty draft and supported moves", allowsAnEmptyEditorDraftAndEverySupportedMove},
        {"duplicate nondeterministic transitions", permitsDuplicateTransitionsAsNondeterministicChoices},
    });
}
