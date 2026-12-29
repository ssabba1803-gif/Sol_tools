#pragma once

#include <QString>

inline void setErrText(QString* err, const QString& msg) {
  if (err) {
    *err = msg;
  }
}
