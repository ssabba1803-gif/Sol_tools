#pragma once

#include <QString>

namespace cmd::detail {

bool isStopWord(const QString& w);
bool hasHangul(const QString& s);
bool hasMakeToken(const QString& s);
bool hasExecIntent(const QString& s);
bool hasPathToken(const QString& s);
bool hasExplicitCommand(const QString& s);
bool bareMake(const QString& s);
bool makeIsVerb(const QString& s);
bool validTarget(const QString& t);

}  // namespace cmd::detail
