// SPDX-License-Identifier: LGPL-2.1-or-later
// SPDX-FileCopyrightText: 2026 Jinyu Yang
//
// tests/main.cpp -- test registry storage and command-line runner for `onze_tests`.
//
// Usage: onze_tests [filter]
// Runs every registered TEST(name) whose name contains `filter` (or all tests
// when omitted), isolating uncaught exceptions per test so remaining tests run.

#include <chrono>
#include <cstdio>
#include <cstring>
#include <exception>
#include <vector>

#include "test.h"

namespace onze_test {

// Function-local statics guarantee initialization before any TEST() registers
// across translation units (avoids static initialization order issues).
std::vector<Case>& registry() {
  static std::vector<Case> r;
  return r;
}
int& failures() {
  static int f = 0;
  return f;
}
int& checks() {
  static int c = 0;
  return c;
}

}  // namespace onze_test

namespace {

// Runs one test case. Returns false if the test exited via an uncaught exception.
bool run(const onze_test::Case& c) {
  try {
    c.fn();
    return true;
  } catch (const std::exception& e) {
    std::printf("    uncaught exception: %s\n", e.what());
  } catch (...) {
    std::printf("    uncaught exception of an unknown type\n");
  }
  return false;
}

}  // namespace

// Exit status: 0 if all the tests passed, 1 if a test failed or no test ran,
// 2 if the arguments are incorrect.
int main(int argc, char** argv) {
  if (argc > 2) {
    std::fprintf(stderr, "usage: %s [filter]\n", argv[0]);
    return 2;
  }
  const char* filter = argc > 1 ? argv[1] : "";
  int failed = 0, ran = 0;
  long long total_checks = 0;
  for (const auto& c : onze_test::registry()) {
    if (*filter && !std::strstr(c.name, filter)) continue;
    onze_test::failures() = 0;
    onze_test::checks() = 0;
    const auto t0 = std::chrono::steady_clock::now();
    const bool threw = !run(c);
    const double ms =
        std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
    ++ran;
    total_checks += onze_test::checks();
    if (threw || onze_test::failures() > 0) {
      ++failed;
      std::printf("FAIL  %s  (%d of %d checks failed%s, %.0f ms)\n", c.name, onze_test::failures(),
                  onze_test::checks(), threw ? ", exception" : "", ms);
    } else {
      std::printf("ok    %s  (%d checks, %.0f ms)\n", c.name, onze_test::checks(), ms);
    }
  }
  std::printf("%d tests, %d failed, %lld checks\n", ran, failed, total_checks);
  // Treat zero executed tests as failure to catch filter typos and empty builds.
  if (ran == 0) {
    if (*filter) {
      std::fprintf(stderr, "error: no test name contains \"%s\"\n", filter);
    } else {
      std::fprintf(stderr, "error: no tests are registered\n");
    }
    return 1;
  }
  return failed == 0 ? 0 : 1;
}
