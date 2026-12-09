#pragma once

#include "cflap/model.h"

#include <initializer_list>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

struct TestCase {
    std::string name;
    void (*run)();
};

inline void require(bool condition, const char* message) {
    if (!condition) {
        throw std::runtime_error(message);
    }
}

inline cflap::LbaAutomaton machineWithStates(
    std::initializer_list<cflap::LbaState> states,
    int startState = 0,
    std::string inputAlphabet = "ab",
    char blankSymbol = '_') {
    cflap::LbaAutomaton machine;
    machine.states.assign(states);
    machine.startState = startState;
    machine.inputAlphabet = std::move(inputAlphabet);
    machine.blankSymbol = blankSymbol;
    return machine;
}

void addSimulatorTests(std::vector<TestCase>& tests);
void addStateNameTests(std::vector<TestCase>& tests);
void addValidationTests(std::vector<TestCase>& tests);
void addStorageTests(std::vector<TestCase>& tests);
