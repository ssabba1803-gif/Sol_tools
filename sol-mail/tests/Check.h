#pragma once

#include <QCoreApplication>
#include <QElapsedTimer>
#include <QThread>
#include <functional>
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

inline bool waitUntil(const std::function<bool()>& cond, int ms = 4000) {
  QElapsedTimer t;
  t.start();
  while (!cond() && t.elapsed() < ms) {
    QCoreApplication::processEvents(QEventLoop::AllEvents, 20);
    QThread::msleep(5);
  }
  return cond();
}

inline void pump(int ms) {
  QElapsedTimer t;
  t.start();
  while (t.elapsed() < ms) {
    QCoreApplication::processEvents(QEventLoop::AllEvents, 20);
    QThread::msleep(5);
  }
}

inline int finishTest(const char* name) {
  if (g_failures) {
    std::cerr << name << ": " << g_failures << " failure(s)\n";
    return 1;
  }
  std::cout << name << ": PASS\n";
  return 0;
}
