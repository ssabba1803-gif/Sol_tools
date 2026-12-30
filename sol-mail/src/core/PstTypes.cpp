#include "core/PstTypes.h"

namespace pstbackup {

namespace {

QString fmtMb(qint64 bytes) {
  const double mb = double(bytes) / (1024.0 * 1024.0);
  return QStringLiteral("%1 MB").arg(mb, 0, 'f', 1);
}

QString keyPart(const QString& s) {
  QString out = s;
  out.remove(QLatin1Char('\t'));
  out.remove(QLatin1Char('\n'));
  out.remove(QLatin1Char('\r'));
  out.remove(QChar(0));
  return out.trimmed();
}

}  // namespace

QString Error::text() const {
  if (title.isEmpty() && cause.isEmpty() && action.isEmpty()) {
    return QString();
  }
  return QStringLiteral("① %1\n② %2\n③ %3").arg(title, cause, action);
}

Error makeError(ErrorCode code, const QString& title, const QString& cause,
                const QString& action) {
  Error e;
  e.code = code;
  e.title = title;
  e.cause = cause;
  e.action = action;
  return e;
}

Error makeNotRunningError() {
  return makeError(
      ErrorCode::OutlookNotRunning,
      QStringLiteral("Classic Outlook에 연결하지 못했습니다"),
      QStringLiteral("Classic Outlook이 실행 중이 아니거나 설치되어 있지 "
                     "않습니다. 새 Outlook(웹)은 PST 백업을 지원하지 않으며 "
                     "Linux/macOS에서는 이 기능을 쓸 수 없습니다."),
      QStringLiteral("Windows에서 Classic Outlook을 실행한 상태로 다시 "
                     "시도하세요. 계속 실패하면 Outlook [파일 → 정보]에서 "
                     "Classic Outlook인지 확인하세요."));
}

Error makePolicyError(const QString& detail) {
  QString cause = QStringLiteral(
      "회사 보안 정책으로 로컬 PST 생성이 제한되었거나 경로 권한이 "
      "없습니다.");
  if (!detail.trimmed().isEmpty()) {
    cause += QStringLiteral(" (%1)").arg(detail.trimmed());
  }
  return makeError(
      ErrorCode::PolicyBlocked,
      QStringLiteral("PST 파일을 만들 수 없습니다"),
      cause,
      QStringLiteral("쓰기 가능한 다른 로컬 폴더를 선택하세요. Outlook [파일 → "
                     "정보 → 계정 설정 → 데이터 파일]에서 정책을 확인하고, "
                     "계속 막히면 IT 관리자에게 PST 허용을 요청하세요."));
}

Error makeDiskFullError(qint64 needBytes, qint64 availBytes) {
  QString cause = QStringLiteral("PST 파일을 저장할 디스크 공간이 부족합니다.");
  if (needBytes >= 0 && availBytes >= 0) {
    cause = QStringLiteral("필요 약 %1 / 남은 공간 %2 — PST 파일을 저장할 "
                           "디스크 공간이 부족합니다.")
                .arg(fmtMb(needBytes), fmtMb(availBytes));
  }
  return makeError(
      ErrorCode::DiskFull,
      QStringLiteral("디스크 공간이 부족합니다"),
      cause,
      QStringLiteral("다른 드라이브를 선택하거나 공간을 확보한 뒤 다시 "
                     "시도하세요. 이미 복사된 메일은 건너뛰고 이어서 "
                     "진행합니다."));
}

Error makeBadPathError(const QString& path) {
  const QString tail = path.trimmed().isEmpty()
                           ? QStringLiteral("PST 저장 경로가 비어 있습니다.")
                           : QStringLiteral("PST 저장 경로(%1)를 쓸 수 없습니다.")
                                 .arg(path);
  return makeError(ErrorCode::BadPath,
                   QStringLiteral("저장 경로를 사용할 수 없습니다"), tail,
                   QStringLiteral("'.pst' 확장자와 쓰기 가능한 로컬 폴더를 "
                                  "선택한 뒤 다시 시도하세요."));
}

Error makeIoError(const QString& detail) {
  return makeError(
      ErrorCode::IoError, QStringLiteral("PST 백업 중 오류가 발생했습니다"),
      detail.trimmed().isEmpty()
          ? QStringLiteral("Outlook 또는 파일 시스템이 요청을 거부했습니다.")
          : detail,
      QStringLiteral("Classic Outlook을 다시 실행한 뒤 재시도하세요. 이미 "
                     "복사된 메일은 건너뛰므로 이어서 진행됩니다."));
}

Error makeNoScopeError() {
  return makeError(
      ErrorCode::NoScope, QStringLiteral("백업할 폴더를 선택하세요"),
      QStringLiteral("받은편지함과 보낸편지함이 모두 해제되어 있습니다."),
      QStringLiteral("최소 한 폴더(받은편지함 또는 보낸편지함)를 선택한 뒤 "
                     "다시 시도하세요."));
}

QString Progress::text() const {
  return QStringLiteral("%1 복사 중… %2 / %3통 (복사 %4 · 건너뜀 %5)")
      .arg(label)
      .arg(done)
      .arg(total)
      .arg(copied)
      .arg(skipped);
}

QString mailKey(const MailRef& m) {
  const QString mid = keyPart(m.messageId);
  if (!mid.isEmpty()) {
    return QStringLiteral("m:%1|%2").arg(mid).arg(m.receivedMs);
  }
  return QStringLiteral("e:%1").arg(keyPart(m.entryId));
}

}  // namespace pstbackup
