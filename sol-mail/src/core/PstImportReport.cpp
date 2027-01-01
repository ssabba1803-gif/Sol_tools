#include "core/PstImportService.h"

#include <QStringList>

namespace pstimport {

namespace {
constexpr int kReasonMaxCols = 96;

// One-line reason ("title — cause") shown next to the partial summary.
QString reasonLine(const pstbackup::Error& e) {
  QString cause = e.cause.trimmed();
  cause.replace(QLatin1Char('\n'), QLatin1Char(' '));
  QString line = e.title.trimmed();
  if (!cause.isEmpty()) {
    line = line.isEmpty() ? cause
                          : line + QStringLiteral(" — ") + cause;
  }
  if (line.size() > kReasonMaxCols) {
    line = line.left(kReasonMaxCols - 1) + QStringLiteral("…");
  }
  return line;
}
}  // namespace

QString Report::summary() const {
  if (canceled) {
    return QStringLiteral("PST 불러오기 취소됨 — 가져옴 %1통 · 건너뜀 %2통")
        .arg(imported)
        .arg(skipped);
  }
  if (!ok) {
    return error.text();
  }
  const QString head = partial() ? QStringLiteral("부분 완료")
                                 : QStringLiteral("완료");
  QString text =
      QStringLiteral("PST 불러오기 %1 — %2통 가져옴 · 건너뜀 %3통 · 실패 %4통 "
                     "· 폴더 %5개 (%6)")
          .arg(head)
          .arg(imported)
          .arg(skipped)
          .arg(failed)
          .arg(folders)
          .arg(stem);
  if (truncated) {
    text += QStringLiteral(" · 폴더 %1개 제한 초과로 일부 폴더 누락")
                .arg(kMaxPstFolders);
  }
  if (failed > 0) {
    text += QStringLiteral(" · 실패 사유: %1").arg(reasonLine(error));
  }
  return text;
}

QString Report::warning() const {
  QStringList lines;
  if (truncated) {
    lines << QStringLiteral(
                 "폴더가 %1개 제한을 넘어 앞쪽 폴더만 가져왔습니다. 뒤쪽 폴더의 "
                 "메일은 아직 가져오지 않았습니다. 필요하면 Outlook에서 .pst를 "
                 "폴더가 적은 파일로 나눈 뒤 각각 불러오세요.")
                 .arg(kMaxPstFolders);
  }
  if (failed > 0) {
    lines << QStringLiteral(
                 "메일 %1통을 가져오지 못해 이번 불러오기에서 제외했습니다"
                 "(성공으로 기록하지 않았습니다). 같은 .pst를 다시 불러오면 "
                 "실패한 메일만 다시 시도합니다.")
                 .arg(failed);
    lines << reasonLine(error);
  }
  if (legacyAmbiguous) {
    lines << QStringLiteral(
        "이전 버전에서 가져온 같은 이름의 PST 기록이 다른 PST 파일과 겹쳐 자동 "
        "이관하지 않았습니다. 중복 가져오기는 건너뛰었습니다.");
  }
  return lines.join(QLatin1Char('\n'));
}

}  // namespace pstimport
