#include <QDateTime>
#include <QTemporaryDir>

#include "Check.h"
#include "ExportVerifyFixture.h"

using namespace verifyfix;
using namespace backupfix;

namespace {

// Min+Bird HIGH: 손상 압축 스트림은 실패로 기록되고(backed_up=0), 고친 뒤
// 다음 백업에서 재시도해 성공한다.
int runCorruptCompressedTest() {
  QTemporaryDir tmp;
  CHECK(tmp.isValid());
  CompressedCase c;
  setupCase(&c, tmp.path(), true);
  writeBytes(c.attPath, QByteArray("not-a-valid-gzip-stream"));
  const qint64 now = QDateTime::currentMSecsSinceEpoch();
  const BackupReport r1 = runBackup(c, now);
  std::cout << r1.summary().toStdString() << "\n";
  CHECK(!r1.ok && r1.failed == 1 && r1.exportedMails == 0);
  CHECK(r1.error.contains(QStringLiteral("손상")));
  CHECK(countFiles(c.bk + "/mail", ".eml") == 0);
  writeBytes(c.attPath, c.validBytes);
  const BackupReport r2 = runBackup(c, now + 5000);
  CHECK(r2.ok && r2.failed == 0 && r2.exportedMails == 1);
  CHECK(countFiles(c.bk + "/mail", ".eml") == 1);
  return 0;
}

// 압축은 풀리지만 원본 크기가 다른 첨부 -> 실패, 크기가 맞아도 해시가 다르면
// 실패. 고친 뒤에는 재시도해 성공한다.
int runSizeAndHashMismatchTest() {
  QTemporaryDir tmp;
  CHECK(tmp.isValid());
  CompressedCase c;
  setupCase(&c, tmp.path(), true);
  const qint64 now = QDateTime::currentMSecsSinceEpoch();
  const QByteArray longer = c.payload + QByteArray("extra");
  writeBytes(c.attPath, qCompress(longer, 6));
  const BackupReport r1 = runBackup(c, now);
  CHECK(!r1.ok && r1.failed == 1 && r1.exportedMails == 0);
  CHECK(r1.error.contains(QStringLiteral("크기")));
  // Same length, different content -> valid size, wrong SHA-256.
  QByteArray other = c.payload;
  other[0] = other.at(0) == 'a' ? 'b' : 'a';
  writeBytes(c.attPath, qCompress(other, 6));
  const BackupReport r2 = runBackup(c, now + 1000);
  CHECK(!r2.ok && r2.failed == 1 && r2.exportedMails == 0);
  CHECK(r2.error.contains(QStringLiteral("해시")));
  writeBytes(c.attPath, c.validBytes);
  const BackupReport r3 = runBackup(c, now + 2000);
  CHECK(r3.ok && r3.failed == 0 && r3.exportedMails == 1);
  return 0;
}

}  // namespace

int runExportVerifyTests() {
  runCorruptCompressedTest();
  runSizeAndHashMismatchTest();
  return g_failures;
}
