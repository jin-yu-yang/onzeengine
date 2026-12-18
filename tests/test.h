// SPDX-License-Identifier: LGPL-2.1-or-later
// SPDX-FileCopyrightText: 2026 Jinyu Yang
//
// tests/test.h -- minimal test harness with no external dependencies.
//
// Usage:
//   TEST(name) {
//     CHECK(cond);
//     CHECK_MSG(cond, msg);
//     CHECK_EQ(a, b);
//     CHECK_NEAR(a, b, tol);
//     CHECK_NEAR_MSG(a, b, tol, msg);
//   }
//
// `tests/main.cpp` provides the registry storage and `onze_tests [filter]`
// runner, which executes all registered tests whose name contains `filter`.
#pragma once

#include <cmath>
#include <concepts>
#include <cstdio>
#include <iterator>
#include <limits>
#include <string>
#include <string_view>
#include <type_traits>
#include <vector>

namespace onze_test {

struct Case {
  const char* name;
  void (*fn)();
};

// Registry and per-test counters (defined in tests/main.cpp via function-local
// statics so TEST() registration is independent of translation-unit init order).
std::vector<Case>& registry();
int& failures();  // Failed checks of the running test.
int& checks();    // All checks of the running test.

// Registers one TEST() case during static initialization.
struct Reg {
  Reg(const char* name, void (*fn)()) { registry().push_back({name, fn}); }
};

// Records a failed check; prints only the first `max_printed` failures per test.
inline void fail(const char* file, int line, const std::string& msg) {
  constexpr int max_printed = 20;
  if (failures() < max_printed) {
    std::printf("    %s:%d: %s\n", file, line, msg.c_str());
  } else if (failures() == max_printed) {
    std::printf("    ... (more failures are not shown)\n");
  }
  ++failures();
}

// Short decimal text (9 significant digits), used by CHECK_NEAR diagnostics.
inline std::string fmt(double v) {
  char buf[64];
  std::snprintf(buf, sizeof buf, "%.9g", v);
  return buf;
}

// A type readable by range-based `for`, excluding self-yielding ranges such as
// `std::filesystem::path` whose iterator dereferences back to `T` (which would
// recurse infinitely in `fmt_exact`).
template <class T>
concept Iterable = requires(const T& v) {
  std::begin(v);
  std::end(v);
  requires !std::same_as<std::remove_cvref_t<decltype(*std::begin(v))>, T>;
};

// Full-precision diagnostic text for CHECK_EQ and ambiguous CHECK_NEAR failures.
// Formats enums (underlying type), exact integers (plus hex for unsigned > 0xff),
// floating-point values to `max_digits10`, nullptr, string-like types, and
// Iterable containers; unsupported types fall back to "{?}".
template <class T>
std::string fmt_exact(const T& v) {
  if constexpr (std::is_enum_v<T>) {
    return fmt_exact(static_cast<std::underlying_type_t<T>>(v));
  } else if constexpr (std::signed_integral<T>) {
    return std::to_string(static_cast<long long>(v));
  } else if constexpr (std::unsigned_integral<T>) {
    // Large values also show the hexadecimal form, for hash and RNG outputs.
    const auto u = static_cast<unsigned long long>(v);
    char hex[32] = "";
    if (u > 0xff) std::snprintf(hex, sizeof hex, " (0x%llx)", u);
    return std::to_string(u) + hex;
  } else if constexpr (std::floating_point<T>) {
    char buf[64];
    std::snprintf(buf, sizeof buf, "%.*Lg", std::numeric_limits<T>::max_digits10,
                  static_cast<long double>(v));
    return buf;
  } else if constexpr (std::is_null_pointer_v<T>) {
    return "nullptr";
  } else if constexpr (std::convertible_to<const T&, std::string_view>) {
    if constexpr (std::is_pointer_v<T>) {
      // Avoid constructing std::string_view from nullptr (undefined behavior).
      if (!v) return "nullptr";
    }
    return '"' + std::string(std::string_view(v)) + '"';
  } else if constexpr (Iterable<T>) {
    std::string s = "{";
    for (const auto& x : v) s += (s.size() > 1 ? ", " : "") + fmt_exact(x);
    return s + "}";
  } else {
    return "{?}";
  }
}

// Raw character pointer; `==` on two C strings compares addresses, not contents.
template <class T>
concept CString = std::is_pointer_v<T> && std::convertible_to<T, std::string_view>;

// Failure text for CHECK_EQ: "<expr>: <a> vs <b>". Rejects comparing two raw C strings.
template <class A, class B>
std::string mismatch(const char* expr, const A& a, const B& b) {
  static_assert(!(CString<A> && CString<B>),
                "CHECK_EQ compares the addresses of two C strings. Use std::string_view.");
  return std::string(expr) + ": " + fmt_exact(a) + " vs " + fmt_exact(b);
}

// Failure text for CHECK_NEAR: "<expr>: <a> vs <b> (tol <tol>)".
// Upgrades to full precision when the short texts collide, and flags invalid tolerances.
inline std::string mismatch(const char* expr, double a, double b, double tol) {
  // If the short texts are the same, show all the digits.
  const bool exact = fmt(a) == fmt(b);
  return std::string(expr) + ": " + (exact ? fmt_exact(a) : fmt(a)) + " vs " +
         (exact ? fmt_exact(b) : fmt(b)) + " (tol " + fmt(tol) +
         (tol >= 0.0 ? ")" : ", must be >= 0)");
}

// Near-equality check for CHECK_NEAR:
//   - Negative or NaN tolerance always fails (treated as a test error).
//   - Two NaN values match: NaN represents "not reached" in lab/golden/*.csv.
//   - `a == b` accepts equal infinities, where `a - b` would produce NaN.
inline bool is_near(double a, double b, double tol) {
  return tol >= 0.0 && ((std::isnan(a) && std::isnan(b)) || a == b || std::fabs(a - b) <= tol);
}

}  // namespace onze_test

// Defines and auto-registers a test case named `name`.
// Static linkage keeps helpers TU-local, so keep test names unique across files.
#define TEST(name)                                      \
  static void test_##name();                            \
  static onze_test::Reg reg_##name(#name, test_##name); \
  static void test_##name()

// The CHECK macros evaluate each operand once and evaluate `msg` (a C string or
// std::string) only when the check fails.
//
// Public macros wrap operands in parentheses before forwarding to an `*_IMPL`
// macro so a comma produced by macro expansion in an operand does not split
// arguments, e.g. `CHECK(IS_SAME)` with `#define IS_SAME std::is_same_v<A, B>`.

// Implementation of CHECK and CHECK_MSG. `text` is the failure message.
#define ONZE_TEST_CHECK_IMPL(cond, text)                      \
  do {                                                        \
    ++onze_test::checks();                                    \
    if (!(cond)) onze_test::fail(__FILE__, __LINE__, (text)); \
  } while (0)

#define CHECK(cond) ONZE_TEST_CHECK_IMPL((cond), "CHECK(" #cond ")")

#define CHECK_MSG(cond, msg) ONZE_TEST_CHECK_IMPL((cond), std::string("CHECK(" #cond ") ") + (msg))

// Compares any two values supporting `==` (rejects two raw C strings; use std::string_view).
#define CHECK_EQ(a, b)                                                                          \
  do {                                                                                          \
    ++onze_test::checks();                                                                      \
    const auto onze_a_ = (a);                                                                   \
    const auto onze_b_ = (b);                                                                   \
    if (!(onze_a_ == onze_b_))                                                                  \
      onze_test::fail(__FILE__, __LINE__, onze_test::mismatch(#a " == " #b, onze_a_, onze_b_)); \
  } while (0)

// Implementation of CHECK_NEAR and CHECK_NEAR_MSG. Operands convert to double;
// `expr` is the comparison label and `suffix` is appended to the failure text.
#define ONZE_TEST_CHECK_NEAR_IMPL(a, b, tol, expr, suffix)                                \
  do {                                                                                    \
    ++onze_test::checks();                                                                \
    const double onze_a_ = (a);                                                           \
    const double onze_b_ = (b);                                                           \
    const double onze_tol_ = (tol);                                                       \
    if (!onze_test::is_near(onze_a_, onze_b_, onze_tol_))                                 \
      onze_test::fail(__FILE__, __LINE__,                                                 \
                      onze_test::mismatch(expr, onze_a_, onze_b_, onze_tol_) + (suffix)); \
  } while (0)

#define CHECK_NEAR(a, b, tol) ONZE_TEST_CHECK_NEAR_IMPL((a), (b), (tol), #a " ~ " #b, "")

#define CHECK_NEAR_MSG(a, b, tol, msg) \
  ONZE_TEST_CHECK_NEAR_IMPL((a), (b), (tol), #a " ~ " #b, std::string(" ") + (msg))
