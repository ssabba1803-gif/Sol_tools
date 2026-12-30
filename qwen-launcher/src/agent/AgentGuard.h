#pragma once

#include <QJsonObject>
#include <QString>
#include <QStringList>

namespace guard {

// Resolve a model-supplied path against the workspace root. Rejects any
// path that escapes the root (.. traversal, absolute outside, symlinks,
// broken symlinks and their parent components).
QString resolvePath(const QString& root, const QString& requested,
                    QString* error = nullptr);
// True when the path stays inside root (after clean/canonical checks).
bool withinRoot(const QString& root, const QString& path);

// Lowercased program name without .exe ("\rm", "/bin/rm", "CMD.EXE").
inline QString programName(const QString& raw) {
  QString s = raw.trimmed();
  s.replace(QLatin1Char('\\'), QLatin1Char('/'));
  s.remove(QLatin1Char('"'));
  const int slash = s.lastIndexOf(QLatin1Char('/'));
  if (slash >= 0) {
    s = s.mid(slash + 1);
  }
  s = s.toLower();
  if (s.endsWith(QLatin1String(".exe"))) {
    s.chop(4);
  }
  return s;
}

namespace detail {
bool isShellProgram(const QString& prog);
// True when the lowercased command text contains a destructive pattern,
// including ones wrapped inside sh/bash/cmd/powershell -c strings.
bool hasDangerousPattern(const QString& fullLower, QString* reason);
// Shell-string patterns added by the second audit (find -delete etc).
bool extendedShellPatterns(const QString& fullLower, QString* reason);
// Strips leading wrappers (env/timeout/busybox) to the effective command.
QStringList stripEnv(const QStringList& cur);
QStringList stripTimeout(const QStringList& cur);
QStringList unwrapWrappers(const QStringList& argv);
// Auto-mode only: inline code flags (-c/-e) and in-place sed -i.
bool autoModeInlineBlocked(const QStringList& eff, QString* reason);
// Blocked in every mode: find -delete, git clean, xargs rm, rm -r /abs.
bool destructiveExtended(const QStringList& eff, QString* reason);
}  // namespace detail

// Returns true only for commands allowed to run. In autoMode shells and
// interpreters (sh/bash/cmd/powershell/pwsh/wscript/cscript/mshta) are
// rejected, including when hidden behind env/timeout/busybox wrappers.
bool checkCommand(const QStringList& argv, QString* reason = nullptr,
                  bool autoMode = false);
QString describeArgv(const QStringList& argv);
// Single parser for the "run" tool arguments, shared by preview and exec.
QStringList runArgvFromArgs(const QJsonObject& args);

}  // namespace guard
