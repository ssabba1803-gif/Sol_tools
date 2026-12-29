#pragma once

#include <iostream>

inline int g_failures = 0;

#define CHECK(cond)                                                        \
  do {                                                                     \
    if (!(cond)) {                                                         \
      ++g_failures;                                                        \
      std::cerr << "FAIL " << __FILE__ << ":" << __LINE__ << " " #cond     \
                << "\n";                                                   \
    }                                                                      \
  } while (0)

inline int finishTest(const char* name) {
  if (g_failures) {
    std::cerr << name << ": " << g_failures << " failure(s)\n";
    return 1;
  }
  std::cout << name << ": PASS\n";
  return 0;
}
