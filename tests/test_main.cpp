#include "test_support.h"

#include <exception>
#include <iostream>

int main() {
    std::vector<TestCase> tests;
    addSimulatorTests(tests);
    addStateNameTests(tests);
    addValidationTests(tests);
    addStorageTests(tests);

    int failures = 0;
    for (const auto& test : tests) {
        try {
            test.run();
            std::cout << "[PASS] " << test.name << '\n';
        } catch (const std::exception& exception) {
            ++failures;
            std::cerr << "[FAIL] " << test.name << ": "
                      << exception.what() << '\n';
        }
    }

    std::cout << tests.size() - static_cast<std::size_t>(failures)
              << '/' << tests.size() << " tests passed.\n";
    return failures == 0 ? 0 : 1;
}
