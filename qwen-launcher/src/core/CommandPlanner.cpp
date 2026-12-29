#include "core/CommandPlanner.h"

#include <QFileInfo>
#include <QRegularExpression>

#include "core/MakeText.h"
#include "core/PathMapper.h"

namespace cmd {

namespace {

QRegularExpression makeRegex() {
  return QRegularExpression(
      QStringLiteral(R"((?:^|[^A-Za-z0-9_])make\b(?:\s+([A-Za-z0-9_.-]+))?)"));
}

QString makeCmd(const CommandPlan& plan) {
  if (plan.target.isEmpty()) {
    return QStringLiteral("make");
  }
  return QStringLiteral("make ") + plan.target;
}

CommandPlan planSsh(CommandPlan plan, const QString& p,
                    const QString& sshHost, const QString& pathMap) {
  const QString mapped = paths::mapToLinux(p, pathMap);
  if (mapped.isEmpty()) {
    plan.error = QStringLiteral("경로 매핑이 없습니다. ⚙ 설정의 경로 매핑에 "
                                "예: Z:\\\\ -> /home/sol/work/ 를 입력하세요");
    return plan;
  }
  if (mapped.contains(QLatin1Char('\''))) {
    plan.error = QStringLiteral("경로에 작은따옴표가 있어 실행할 수 없습니다");
    return plan;
  }
  plan.remoteDir = mapped;
  const QString remote =
      QStringLiteral("cd '%1' && %2").arg(mapped, makeCmd(plan));
  plan.program = QStringLiteral("ssh");
  plan.args = QStringList{QStringLiteral("-o"),
                          QStringLiteral("BatchMode=yes"),
                          QStringLiteral("-o"),
                          QStringLiteral("ConnectTimeout=10"),
                          QStringLiteral("-T"), sshHost.trimmed(), remote};
  plan.display =
      QStringLiteral("ssh %1 \"%2\"").arg(sshHost.trimmed(), remote);
  plan.valid = true;
  return plan;
}

CommandPlan planLocal(CommandPlan plan, const QString& p) {
  const QFileInfo fi(p);
  if (!fi.exists() || !fi.isDir()) {
    plan.error = QStringLiteral("작업 폴더가 존재하지 않습니다: %1").arg(p);
    return plan;
  }
  plan.workDir = fi.absoluteFilePath();
  plan.program = QStringLiteral("make");
  plan.args = plan.target.isEmpty() ? QStringList()
                                    : QStringList{plan.target};
  plan.display = QStringLiteral("cd \"%1\" && %2").arg(p, makeCmd(plan));
  plan.valid = true;
  return plan;
}

}  // namespace

bool isMakeRequest(const QString& text) {
  if (!detail::hasMakeToken(text)) {
    return false;
  }
  const QString t = text.trimmed();
  if (detail::hasHangul(t) && detail::hasExecIntent(t)) {
    return true;
  }
  if (detail::hasPathToken(t) && !detail::makeIsVerb(t)) {
    return true;
  }
  if (detail::hasExplicitCommand(t)) {
    return true;
  }
  return detail::bareMake(t);
}

QString extractTarget(const QString& text) {
  const QRegularExpressionMatch m = makeRegex().match(text);
  if (!m.hasMatch()) {
    return QString();
  }
  const QString t = m.captured(1).trimmed();
  if (!detail::validTarget(t)) {
    return QString();
  }
  return t;
}

CommandPlan planMake(const QString& path, const QString& text,
                     const QString& sshHost, const QString& pathMap) {
  CommandPlan plan;
  plan.isMake = isMakeRequest(text);
  if (!plan.isMake) {
    plan.error = QStringLiteral("make 실행 요청이 아닙니다.");
    return plan;
  }
  const QString p = path.trimmed();
  if (p.isEmpty()) {
    plan.error = QStringLiteral("작업 폴더 경로가 필요합니다. 예: "
                                "/home/sol/work/sim 또는 Z:\\\\sim\\\\run1");
    return plan;
  }
  if (paths::hasParentTraversal(p)) {
    plan.error = QStringLiteral(
        "경로에 ..(상위 폴더)가 있어 실행할 수 없습니다.");
    return plan;
  }
  const QString host = sshHost.trimmed();
  if (!host.isEmpty() && !paths::validSshHost(host)) {
    plan.error = QStringLiteral(
        "SSH 호스트 형식이 올바르지 않습니다 (user@host, '-'로 시작 금지).");
    return plan;
  }
  plan.target = extractTarget(text);
  if (!host.isEmpty()) {
    return planSsh(plan, p, host, pathMap);
  }
  return planLocal(plan, p);
}

}  // namespace cmd
