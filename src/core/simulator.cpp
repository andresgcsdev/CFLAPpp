#include "cflap/simulator.h"

#include "cflap/validation.h"

#include <algorithm>
#include <array>
#include <cstdint>
#include <limits>
#include <unordered_map>
#include <unordered_set>
#include <utility>

namespace cflap {
namespace {

struct ConfigurationKey {
    int state;
    std::size_t head;
    std::size_t tape;

    bool operator==(const ConfigurationKey&) const = default;
};

struct ConfigurationHash {
    std::size_t operator()(const ConfigurationKey& configuration) const {
        std::size_t hash = std::hash<int>{}(configuration.state);
        const auto combine = [&hash](std::size_t value) {
            hash ^= value + 0x9e3779b9 + (hash << 6) + (hash >> 2);
        };
        combine(std::hash<std::size_t>{}(configuration.head));
        combine(std::hash<std::size_t>{}(configuration.tape));
        return hash;
    }
};

struct SearchNode {
    int state;
    std::size_t head;
    std::size_t tape;
    std::size_t parent;
};

constexpr std::size_t kNoParent = std::numeric_limits<std::size_t>::max();

std::uint64_t transitionKey(int state, unsigned char symbol) {
    return (static_cast<std::uint64_t>(static_cast<unsigned int>(state)) << 8) |
           symbol;
}

} // namespace

LbaSimulationResult simulateLba(const LbaAutomaton& automaton,
                                const std::string& input) {
    LbaSimulationResult result;
    if (!validateAutomaton(automaton, result.error)) {
        return result;
    }
    if (automaton.states.empty() || automaton.startState < 0) {
        result.error = "Set a valid start state before running the machine.";
        return result;
    }
    if (automaton.inputAlphabet.empty()) {
        result.error = "The input alphabet cannot be empty.";
        return result;
    }

    std::array<bool, 256> inputSymbols{};
    for (const unsigned char symbol : automaton.inputAlphabet) {
        inputSymbols[symbol] = true;
    }
    for (const unsigned char symbol : input) {
        if (!inputSymbols[symbol]) {
            result.error = "Input contains a symbol outside the input alphabet: ";
            result.error.push_back(static_cast<char>(symbol));
            return result;
        }
    }

    std::unordered_map<std::uint64_t, std::vector<const LbaTransition*>> transitionIndex;
    transitionIndex.reserve(automaton.transitions.size());
    for (const auto& transition : automaton.transitions) {
        transitionIndex[transitionKey(
            transition.from, static_cast<unsigned char>(transition.read))].push_back(
                &transition);
    }

    // Branches that produce identical tapes share one stored tape string.
    std::unordered_map<std::string, std::size_t> tapeIds;
    std::vector<const std::string*> tapes;
    tapeIds.reserve(4096);
    tapes.reserve(4096);
    const auto internTape = [&tapeIds, &tapes](std::string tape) {
        const auto [inserted, wasInserted] =
            tapeIds.try_emplace(std::move(tape), tapes.size());
        if (wasInserted) {
            tapes.push_back(&inserted->first);
        }
        return inserted->second;
    };

    std::string initialTape = input.empty()
        ? std::string(1, automaton.blankSymbol)
        : input;
    const std::size_t initialTapeId = internTape(std::move(initialTape));

    // Appending successors gives breadth-first order; parent indices rebuild a
    // single accepting trace without copying a path into every search node.
    std::vector<SearchNode> nodes;
    nodes.reserve(4096);
    std::unordered_set<ConfigurationKey, ConfigurationHash> visited;
    visited.reserve(16'384);
    const ConfigurationKey initialKey{automaton.startState, 0, initialTapeId};
    visited.insert(initialKey);
    nodes.push_back({automaton.startState, 0, initialTapeId, kNoParent});

    std::size_t acceptingNode = kNoParent;
    for (std::size_t current = 0; current < nodes.size(); ++current) {
        const SearchNode currentNode = nodes[current];
        if (automaton.states[static_cast<std::size_t>(currentNode.state)].accepting) {
            acceptingNode = current;
            break;
        }

        const std::string& currentTape = *tapes[currentNode.tape];
        const auto matching = transitionIndex.find(transitionKey(
            currentNode.state,
            static_cast<unsigned char>(currentTape[currentNode.head])));
        if (matching == transitionIndex.end()) {
            continue;
        }

        for (const LbaTransition* transition : matching->second) {
            std::size_t nextHead = currentNode.head;
            if (transition->move == 'L') {
                if (nextHead == 0) {
                    continue;
                }
                --nextHead;
            } else if (transition->move == 'R') {
                if (nextHead + 1 >= currentTape.size()) {
                    continue;
                }
                ++nextHead;
            }

            std::size_t nextTapeId = currentNode.tape;
            if (currentTape[currentNode.head] != transition->write) {
                std::string nextTape = currentTape;
                nextTape[currentNode.head] = transition->write;
                nextTapeId = internTape(std::move(nextTape));
            }

            const ConfigurationKey nextKey{transition->to, nextHead, nextTapeId};
            if (!visited.insert(nextKey).second) {
                continue;
            }
            if (nodes.size() >= kConfigurationLimit) {
                result.limitReached = true;
                result.exploredConfigurations = nodes.size();
                return result;
            }

            nodes.push_back(
                {transition->to, nextHead, nextTapeId, current});
        }
    }

    result.exploredConfigurations = nodes.size();
    if (acceptingNode == kNoParent) {
        return result;
    }

    result.accepted = true;
    for (std::size_t index = acceptingNode; index != kNoParent;
         index = nodes[index].parent) {
        const SearchNode& node = nodes[index];
        result.path.push_back(
            {node.state, *tapes[node.tape], node.head});
    }
    std::reverse(result.path.begin(), result.path.end());
    return result;
}

} // namespace cflap
