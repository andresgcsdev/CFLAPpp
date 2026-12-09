#include "cflap/validation.h"

#include <cctype>
#include <unordered_set>

namespace cflap {
namespace {

bool isVisibleSymbol(char symbol) {
    const auto value = static_cast<unsigned char>(symbol);
    return std::isprint(value) != 0 && std::isspace(value) == 0;
}

bool containsWhitespace(const std::string& text) {
    for (const unsigned char character : text) {
        if (std::isspace(character) != 0) {
            return true;
        }
    }
    return false;
}

} // namespace

bool validateAutomaton(const LbaAutomaton& automaton, std::string& error) {
    if (!isVisibleSymbol(automaton.blankSymbol)) {
        error = "The blank symbol must be a visible character.";
        return false;
    }
    for (const char symbol : automaton.inputAlphabet) {
        if (!isVisibleSymbol(symbol)) {
            error = "The input alphabet must contain visible characters without spaces.";
            return false;
        }
    }
    if (automaton.startState < -1 ||
        (automaton.startState >= 0 &&
         static_cast<std::size_t>(automaton.startState) >= automaton.states.size())) {
        error = "The start state refers to a state that does not exist.";
        return false;
    }

    std::unordered_set<std::string> stateNames;
    stateNames.reserve(automaton.states.size());
    for (const auto& state : automaton.states) {
        if (state.name.empty() || containsWhitespace(state.name)) {
            error = "State names must be non-empty and contain no spaces.";
            return false;
        }
        if (!stateNames.insert(state.name).second) {
            error = "State names must be unique.";
            return false;
        }
    }

    for (const auto& transition : automaton.transitions) {
        if (transition.from < 0 ||
            static_cast<std::size_t>(transition.from) >= automaton.states.size() ||
            transition.to < 0 ||
            static_cast<std::size_t>(transition.to) >= automaton.states.size()) {
            error = "A transition refers to a state that does not exist.";
            return false;
        }
        if (!isVisibleSymbol(transition.read) || !isVisibleSymbol(transition.write)) {
            error = "Transition symbols must be visible, non-space characters.";
            return false;
        }
        if (transition.move != 'L' && transition.move != 'R' &&
            transition.move != 'S') {
            error = "Transition moves must be L, R, or S.";
            return false;
        }
    }

    error.clear();
    return true;
}

} // namespace cflap
