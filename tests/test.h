#pragma once

// A deliberately tiny test harness: no third-party dependency, no network needed to build.
//
//   TEST(name) { CHECK(cond); CHECK_EQ(a, b); }
//   int main() { return run_all_tests(); }

#include <functional>
#include <iostream>
#include <string>
#include <vector>

namespace test {

struct Case {
  std::string name;
  std::function<void()> fn;
};

inline std::vector<Case>& registry() {
  static std::vector<Case> cases;
  return cases;
}

inline int& failures() {
  static int count = 0;
  return count;
}

struct Registrar {
  Registrar(std::string name, std::function<void()> fn) {
    registry().push_back({std::move(name), std::move(fn)});
  }
};

inline int run_all_tests() {
  int failed_cases = 0;
  for (const auto& c : registry()) {
    const int before = failures();
    try {
      c.fn();
    } catch (const std::exception& e) {
      ++failures();
      std::cerr << "  exception: " << e.what() << '\n';
    }
    const bool ok = failures() == before;
    if (!ok) ++failed_cases;
    std::cout << (ok ? "[ PASS ] " : "[ FAIL ] ") << c.name << '\n';
  }
  std::cout << registry().size() - failed_cases << '/' << registry().size() << " passed\n";
  return failed_cases == 0 ? 0 : 1;
}

}  // namespace test

#define TEST_CONCAT_INNER(a, b) a##b
#define TEST_CONCAT(a, b) TEST_CONCAT_INNER(a, b)

#define TEST(name)                                                             \
  static void name();                                                          \
  static test::Registrar TEST_CONCAT(registrar_, name)(#name, name);           \
  static void name()

#define CHECK(cond)                                                            \
  do {                                                                         \
    if (!(cond)) {                                                             \
      ++test::failures();                                                      \
      std::cerr << "  " << __FILE__ << ':' << __LINE__ << ": CHECK(" #cond ")" \
                << " failed\n";                                                \
    }                                                                          \
  } while (0)

#define CHECK_EQ(a, b)                                                         \
  do {                                                                         \
    const auto& va_ = (a);                                                     \
    const auto& vb_ = (b);                                                     \
    if (!(va_ == vb_)) {                                                       \
      ++test::failures();                                                      \
      std::cerr << "  " << __FILE__ << ':' << __LINE__ << ": CHECK_EQ(" #a ", " \
                << #b ")\n    left:  " << va_ << "\n    right: " << vb_ << '\n';  \
    }                                                                          \
  } while (0)
