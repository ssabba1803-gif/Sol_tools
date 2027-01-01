#include "core/BackupAttach.h"

#include <QFile>

#include "core/Sha256.h"

namespace backupatt {

bool loadForExport(const AttachmentStore& store, const AttachmentRow& a,
                   QByteArray* out, QString* why) {
  if (a.relPath.isEmpty()) {
    *why = QStringLiteral("백업 중 첨부 파일 경로가 비어 있습니다: %1")
               .arg(a.name);
    return false;
  }
  QFile f(store.absolutePath(a.relPath));
  if (!f.open(QIODevice::ReadOnly)) {
    *why = QStringLiteral("백업 중 첨부 파일을 읽지 못했습니다: %1")
               .arg(a.name);
    return false;
  }
  const QByteArray raw = f.readAll();
  if (f.error() != QFileDevice::NoError) {
    *why = QStringLiteral("백업 중 첨부 파일 읽기 오류: %1").arg(a.name);
    return false;
  }
  // qUncompress returns an empty array on a corrupt/truncated stream.
  const QByteArray bytes = a.compressed ? qUncompress(raw) : raw;
  if (a.compressed && bytes.isEmpty()) {
    *why = QStringLiteral("압축 첨부가 손상되어 풀지 못했습니다: %1")
               .arg(a.name);
    return false;
  }
  if (bytes.size() != a.sizeBytes) {
    *why = QStringLiteral("첨부 크기가 원본과 다릅니다(%1/%2): %3")
               .arg(bytes.size())
               .arg(a.sizeBytes)
               .arg(a.name);
    return false;
  }
  if (!a.sha256.isEmpty() && sha256util::sha256Hex(bytes) != a.sha256) {
    *why = QStringLiteral("첨부 내용이 원본 해시와 다릅니다: %1").arg(a.name);
    return false;
  }
  *out = bytes;
  return true;
}

}  // namespace backupatt
