// SPDX-License-Identifier: MPL-2.0
/* The unit tests' own small runner: a test names itself in check::current and
 * CHECKs what must hold; tests/unit/main.cpp runs every file's tests and
 * fails if any check did. A test file sits where its source file does
 * (src/core/navigator.cpp, tests/unit/core/navigator_test.cpp) and ends with
 * its run_<folder>_<name>_tests(), which main.cpp calls. */
#ifndef AURA_TESTS_UNIT_CHECK_HPP
#define AURA_TESTS_UNIT_CHECK_HPP

#include <math.h>
#include <stdio.h>

namespace check {

extern int failures;
extern const char* current;

inline bool near(float a, float b) {
  return fabsf(a - b) < 0.0005f;
}

}  // namespace check

using check::near;

#define CHECK(condition)                                                                       \
  do {                                                                                         \
    if (!(condition)) {                                                                        \
      ++check::failures;                                                                       \
      fprintf(stderr, "FAIL %s: %s:%d: %s\n", check::current, __FILE__, __LINE__, #condition); \
    }                                                                                          \
  } while (0)

#endif /* AURA_TESTS_UNIT_CHECK_HPP */
