#include "core/PstImportService.h"

#include <QDir>
#include <QElapsedTimer>
#include <QFile>
#include <QFileInfo>
#include <QStorageInfo>
#include <QTemporaryDir>

namespace pstimport {

namespace {
constexpr qint64 kCopyChunk = 4 * 1024 * 1024;
constexpr qint64 kMinFreeBytes = 64 * 1024 * 1024;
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
  return QStringLiteral(
             "PST 불러오기 완료 — %1통 가져옴 · 건너뜀 %2통 · 실패 %3통 · "
             "폴더 %4개 (%5)")
      .arg(imported)
      .arg(skipped)
      .arg(failed)
      .arg(folders)
      .arg(stem);
}

pstbackup::Error validateRequest(const Request& req, QString* outPath) {
  *outPath = QFileInfo(req.pstPath.trimmed()).absoluteFilePath();
  if (req.pstPath.trimmed().isEmpty() || outPath->contains(QChar(0))) {
    return pstbackup::makeError(
        pstbackup::ErrorCode::BadPath,
        QStringLiteral("불러올 .pst 파일이 지정되지 않았습니다"),
        QStringLiteral("원본 .pst 파일 경로가 비어 있습니다."),
        QStringLiteral("찾아보기…로 기존 .pst 파일을 선택한 뒤 다시 "
                       "시도하세요."));
  }
  const QFileInfo fi(*outPath);
  if (!fi.exists() || !fi.isFile()) {
    return pstbackup::makeError(
        pstbackup::ErrorCode::BadPath,
        QStringLiteral("PST 파일을 찾을 수 없습니다"),
        QStringLiteral("경로(%1)에 .pst 파일이 없습니다.").arg(*outPath),
        QStringLiteral("Outlook [파일 → 계정 설정 → 데이터 파일]에서 .pst "
                       "위치를 확인한 뒤 다시 선택하세요."));
  }
  if (!fi.isReadable()) {
    return pstbackup::makeBadPathError(*outPath);
  }
  if (!outPath->endsWith(QStringLiteral(".pst"), Qt::CaseInsensitive)) {
    return pstbackup::makeBadPathError(*outPath);
  }
  return pstbackup::Error();
}

qint64 requiredBytes(qint64 pstBytes) {
  return qMax<qint64>(pstBytes + pstBytes / 10, kMinFreeBytes);
}

Service::Service(MailDatabase& db, AttachmentStore& store,
                 std::shared_ptr<PstReadPort> port)
    : m_db(db), m_store(store), m_port(std::move(port)) {}

void Service::notify(const Progress& p) const {
  if (m_progress) {
    m_progress(p);
  }
}

pstbackup::Error Service::copySource(const QString& src, const QString& dst,
                                     qint64 totalBytes, Report* rep) {
  const QString dir = QFileInfo(dst).absolutePath();
  const qint64 avail = QStorageInfo(dir).bytesAvailable();
  if (avail >= 0 && avail < requiredBytes(totalBytes)) {
    return pstbackup::makeDiskFullError(requiredBytes(totalBytes), avail);
  }
  QFile in(src);
  if (!in.open(QIODevice::ReadOnly)) {
    return pstbackup::makeIoError(
        QStringLiteral("원본 .pst 파일을 읽을 수 없습니다: %1").arg(src));
  }
  QFile out(dst);
  if (!out.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
    return pstbackup::makeIoError(
        QStringLiteral("임시 폴더에 .pst 복사본을 만들 수 없습니다: %1")
            .arg(dst));
  }
  qint64 copied = 0;
  while (!in.atEnd()) {
    if (isCanceled()) {
      rep->canceled = true;
      return pstbackup::Error();
    }
    const QByteArray chunk = in.read(kCopyChunk);
    if (chunk.isEmpty()) {
      break;
    }
    if (out.write(chunk) != chunk.size()) {
      return pstbackup::makeIoError(
          QStringLiteral("임시 .pst 복사본을 쓰지 못했습니다 (디스크 확인)."));
    }
    copied += chunk.size();
    Progress p;
    p.label = QStringLiteral("원본 보호를 위해 .pst 복사 중");
    p.bytes = copied;
    p.foldersTotal = 0;
    notify(p);
  }
  out.flush();
  out.close();
  in.close();
  if (copied != totalBytes) {
    return pstbackup::makeIoError(
        QStringLiteral("원본 .pst 크기(%1바이트)와 복사본(%2바이트)이 "
                       "다릅니다. 파일이 사용 중인지 확인하세요.")
            .arg(totalBytes)
            .arg(copied));
  }
  return pstbackup::Error();
}

}  // namespace pstimport
