#include "cflap/storage.h"

#include "cflap/state_names.h"
#include "cflap/validation.h"

#include <fstream>
#include <iomanip>
#include <unordered_map>
#include <utility>

namespace cflap {
namespace {

constexpr std::size_t kMaximumStateCount = 10'000;
constexpr std::size_t kMaximumTransitionCount = 100'000;
constexpr int kFileVersion = 2;

bool fail(std::string& error, const char* message) {
    error = message;
    return false;
}

} // namespace

bool saveAutomatonFile(const std::string& path, const LbaAutomaton& automaton,
                       std::string& error) {
    if (!validateAutomaton(automaton, error)) {
        return false;
    }

    std::ofstream file(path);
    if (!file) {
        return fail(error, "Could not open the selected file for writing.");
    }

    file << "CFLAP_LBA " << kFileVersion << '\n'
         << std::quoted(automaton.inputAlphabet) << ' '
         << static_cast<int>(static_cast<unsigned char>(automaton.blankSymbol)) << ' ';
    if (automaton.startState >= 0) {
        file << std::quoted(
            automaton.states[static_cast<std::size_t>(automaton.startState)].name);
    } else {
        file << std::quoted(std::string{});
    }

    file << ' ' << inferNextStateId(automaton)
         << '\n' << automaton.states.size() << '\n';
    for (const auto& state : automaton.states) {
        file << std::quoted(state.name) << ' ' << state.x << ' ' << state.y << ' '
             << state.accepting << '\n';
    }
    file << automaton.transitions.size() << '\n';
    for (const auto& transition : automaton.transitions) {
        file << std::quoted(automaton.states[
                    static_cast<std::size_t>(transition.from)].name) << ' '
             << std::quoted(automaton.states[
                    static_cast<std::size_t>(transition.to)].name) << ' '
             << static_cast<int>(static_cast<unsigned char>(transition.read)) << ' '
             << static_cast<int>(static_cast<unsigned char>(transition.write)) << ' '
             << transition.move << '\n';
    }
    if (!file) {
        return fail(error, "An error occurred while writing the automaton file.");
    }

    error.clear();
    return true;
}

bool loadAutomatonFile(const std::string& path, LbaAutomaton& automaton,
                       std::string& error) {
    std::ifstream file(path);
    std::string magic;
    int version = 0;
    int blank = 0;
    std::string startName;
    std::size_t stateCount = 0;
    LbaAutomaton loaded;
    if (!(file >> magic >> version) || magic != "CFLAP_LBA" ||
        (version != 1 && version != kFileVersion)) {
        return fail(error, "The selected file is not a valid CFLAP++ LBA file.");
    }

    if (version == 1) {
        if (!(file >> std::quoted(loaded.inputAlphabet) >> blank >>
              std::quoted(startName) >> stateCount)) {
            return fail(error, "The selected file is not a valid CFLAP++ LBA file.");
        }
    } else if (!(file >> std::quoted(loaded.inputAlphabet) >> blank >>
                 std::quoted(startName) >> loaded.nextStateId >> stateCount)) {
        return fail(error, "The selected file is not a valid CFLAP++ LBA file.");
    }
    if (blank <= 0 || blank > 127 || stateCount > kMaximumStateCount) {
        return fail(error, "The selected file is not a valid CFLAP++ LBA file.");
    }
    loaded.blankSymbol = static_cast<char>(blank);

    std::unordered_map<std::string, int> stateIndices;
    stateIndices.reserve(stateCount);
    loaded.states.reserve(stateCount);
    for (std::size_t index = 0; index < stateCount; ++index) {
        LbaState state;
        if (!(file >> std::quoted(state.name) >> state.x >> state.y >> state.accepting)) {
            return fail(error, "The state data in this file is incomplete.");
        }
        stateIndices.emplace(state.name, static_cast<int>(loaded.states.size()));
        loaded.states.push_back(std::move(state));
    }
    if (!startName.empty()) {
        const auto start = stateIndices.find(startName);
        if (start == stateIndices.end()) {
            return fail(error, "The start state in this file does not exist.");
        }
        loaded.startState = start->second;
    }

    std::size_t transitionCount = 0;
    if (!(file >> transitionCount) ||
        transitionCount > kMaximumTransitionCount) {
        return fail(error, "The transition data in this file is invalid.");
    }
    loaded.transitions.reserve(transitionCount);
    for (std::size_t index = 0; index < transitionCount; ++index) {
        std::string fromName;
        std::string toName;
        int read = 0;
        int write = 0;
        char move = '\0';
        if (!(file >> std::quoted(fromName) >> std::quoted(toName) >>
              read >> write >> move) ||
            read <= 0 || read > 127 || write <= 0 || write > 127) {
            return fail(error, "A transition in this file is invalid.");
        }
        const auto from = stateIndices.find(fromName);
        const auto to = stateIndices.find(toName);
        if (from == stateIndices.end() || to == stateIndices.end()) {
            return fail(error, "A transition references an unknown state.");
        }
        loaded.transitions.push_back({from->second, to->second,
                                      static_cast<char>(read),
                                      static_cast<char>(write), move});
    }

    file >> std::ws;
    if (file.peek() != std::char_traits<char>::eof()) {
        return fail(error, "Unexpected extra data follows the automaton.");
    }
    synchronizeNextStateId(loaded);
    if (!validateAutomaton(loaded, error)) {
        return false;
    }

    automaton = std::move(loaded);
    error.clear();
    return true;
}

} // namespace cflap
