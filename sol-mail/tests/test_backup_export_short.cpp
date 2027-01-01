#include <QDateTime>
#include <QTemporaryDir>

#include "Check.h"
#include "ExportVerifyFixture.h"

using namespace verifyfix;
using namespace backupfix;

// Bird HIGH: 짧은 읽기(잘린 첨부 캐시 파일)는 조용히 빈/부분 첨부로
// 성공하지 않고 해당 메일 내보내기를 실패 처리한다. 복구 후 재시도 성공.
int runExportShortReadTests() {
  QTemporaryDir tmp;
  CHECK(tmp.isValid());
  CompressedCase c;
  setupCase(&c, tmp.path(), false);
  writeBytes(c.attPath, c.payload.left(c.payload.size() / 2));
  const qint64 now = QDateTime::currentMSecsSinceEpoch();
  const BackupReport r1 = runBackup(c, now);
  std::cout << r1.summary().toStdString() << "\n";
  CHECK(!r1.ok && r1.failed == 1 && r1.exportedMails == 0);
  CHECK(r1.error.contains(QStringLiteral("크기")));
  writeBytes(c.attPath, c.validBytes);
  const BackupReport r2 = runBackup(c, now + 1000);
  CHECK(r2.ok && r2.failed == 0 && r2.exportedMails == 1);
  CHECK(countFiles(c.bk + "/attachments") == 1);
  CHECK(countFiles(c.bk + "/mail", ".eml") == 1);
  return g_failures;
}
