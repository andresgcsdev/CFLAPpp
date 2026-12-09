#include "test_support.h"

#include "cflap/storage.h"

#include <chrono>
#include <filesystem>
#include <fstream>
#include <string>

using namespace cflap;

namespace {

class TemporaryFile {
public:
    TemporaryFile() {
        const auto timestamp = std::chrono::steady_clock::now()
                                  .time_since_epoch().count();
        path_ = std::filesystem::temp_directory_path() /
                ("cflap-test-" + std::to_string(timestamp) + ".lba");
    }

    ~TemporaryFile() {
        std::error_code error;
        std::filesystem::remove(path_, error);
    }

    const std::filesystem::path& path() const {
        return path_;
    }

    std::string string() const {
        return path_.string();
    }

private:
    std::filesystem::path path_;
};

void savesAndLoadsACompleteAutomaton() {
    TemporaryFile file;
    auto original = machineWithStates(
        {{"start", 36, 82, false}, {"accept", 240, 150, true}}, 0, "ab", '_');
    original.nextStateId = 42;
    original.transitions = {
        {0, 1, 'a', 'b', 'R'},
        {1, 0, 'b', '_', 'L'},
        {1, 1, '_', '_', 'S'},
    };

    std::string error;
    require(saveAutomatonFile(file.string(), original, error),
            "a valid automaton should save");
    require(error.empty(), "successful save should clear the error");

    LbaAutomaton loaded;
    require(loadAutomatonFile(file.string(), loaded, error),
            "the saved automaton should load");
    require(error.empty(), "successful load should clear the error");
    require(loaded.startState == 0, "the start state should survive round-trip");
    require(loaded.nextStateId == 42,
            "the next automatic state ID should survive round-trip");
    require(loaded.inputAlphabet == "ab" && loaded.blankSymbol == '_',
            "the alphabets should survive round-trip");
    require(loaded.states.size() == 2 && loaded.transitions.size() == 3,
            "states and transitions should survive round-trip");
    require(loaded.states[0].name == "start" &&
                loaded.states[0].x == 36 && loaded.states[0].y == 82 &&
                !loaded.states[0].accepting,
            "state names, positions, and final flags should survive round-trip");
    require(loaded.states[1].accepting,
            "the accepting-state flag should survive round-trip");
    require(loaded.transitions[0].from == 0 && loaded.transitions[0].to == 1 &&
                loaded.transitions[0].read == 'a' &&
                loaded.transitions[0].write == 'b' &&
                loaded.transitions[0].move == 'R',
            "transition data should survive round-trip");
    require(loaded.transitions[2].read == '_' &&
                loaded.transitions[2].write == '_',
            "blank symbols should survive round-trip");
}

void loadsDraftsWithoutAStartState() {
    TemporaryFile file;
    auto original = machineWithStates({{"q0"}}, -1, "a");
    original.nextStateId = 7;
    std::string error;
    require(saveAutomatonFile(file.string(), original, error),
            "a structurally valid draft should save without a start state");

    LbaAutomaton loaded;
    require(loadAutomatonFile(file.string(), loaded, error),
            "a saved draft without a start state should load");
    require(loaded.startState == -1,
            "a missing start state should remain unset after loading");
    require(loaded.nextStateId == 7,
            "the state-name tracker should survive draft round-trip");
}

void migratesVersionOneFilesToTheNextUnusedStateNumber() {
    TemporaryFile file;
    {
        std::ofstream output(file.path());
        output << "CFLAP_LBA 1\n\"a\" 95 \"q0\"\n2\n"
                  "\"q0\" 10 20 0\n\"q8\" 30 40 1\n0\n";
    }

    LbaAutomaton loaded;
    std::string error;
    require(loadAutomatonFile(file.string(), loaded, error),
            "version-one automata should remain loadable");
    require(loaded.nextStateId == 9,
            "legacy files should continue numbering after the largest q-state");
}

void rejectsMalformedFilesWithoutReplacingTheCurrentModel() {
    TemporaryFile file;
    {
        std::ofstream output(file.path());
        output << "CFLAP_LBA 1\n\"a\" 95 \"missing\"\n1\n"
                  "\"q0\" 10 20 0\n0\n";
    }

    auto existing = machineWithStates({{"keep", 4, 5, true}}, 0, "a");
    std::string error;
    require(!loadAutomatonFile(file.string(), existing, error),
            "a file with an unknown start state should be rejected");
    require(!error.empty(), "malformed files should report why they failed");
    require(existing.states.size() == 1 && existing.states[0].name == "keep",
            "a failed load must not partially replace the existing model");
}

void rejectsUnexpectedTrailingFileData() {
    TemporaryFile file;
    {
        std::ofstream output(file.path());
        output << "CFLAP_LBA 1\n\"a\" 95 \"q0\"\n1\n"
                  "\"q0\" 0 0 1\n0\nunexpected\n";
    }

    LbaAutomaton loaded;
    std::string error;
    require(!loadAutomatonFile(file.string(), loaded, error),
            "unexpected trailing data should be rejected");
}

void reportsFileOpenAndModelValidationErrors() {
    TemporaryFile missing;
    LbaAutomaton loaded;
    std::string error;
    require(!loadAutomatonFile(missing.string(), loaded, error),
            "opening a missing file should fail");
    require(!error.empty(), "file-open errors should be reported");

    TemporaryFile output;
    auto invalid = machineWithStates({{"q0"}, {"q0"}});
    require(!saveAutomatonFile(output.string(), invalid, error),
            "invalid automata should not be serialized");
    require(!error.empty(), "save validation errors should be reported");
}

} // namespace

void addStorageTests(std::vector<TestCase>& tests) {
    tests.insert(tests.end(), {
        {"automaton file round-trip", savesAndLoadsACompleteAutomaton},
        {"draft file round-trip", loadsDraftsWithoutAStartState},
        {"legacy state-number migration", migratesVersionOneFilesToTheNextUnusedStateNumber},
        {"transactional invalid load", rejectsMalformedFilesWithoutReplacingTheCurrentModel},
        {"trailing file data", rejectsUnexpectedTrailingFileData},
        {"storage error reporting", reportsFileOpenAndModelValidationErrors},
    });
}
