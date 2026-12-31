#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QTemporaryDir>

#include "BackupFixture.h"
#include "Check.h"
#include "SampleMails.h"
#include "core/AttachmentStore.h"
#include "core/BackupService.h"
#include "core/EmlFolderSource.h"
#include "core/Sha256.h"

using namespace backupfix;

namespace {

// C-1: stat 크기가 아니라 실제로 읽은 양(64MiB+1)으로 초과 파일을 거부한다.
int runEmlSizeLimitTest() {
  QTemporaryDir tmp;
  CHECK(tmp.isValid());
  const QString dir = tmp.path() + "/eml";
  QDir().mkpath(dir);
  const qint64 now = QDateTime::currentMSecsSinceEpoch();
  writeFile(dir + "/small.eml", sample::emlWaiting(now), now);
  const qint64 kMax = 64LL * 1024 * 1024;
  QFile big(dir + "/huge.eml");
  CHECK(big.open(QIODevice::WriteOnly));
  big.write("Subject: big\r\nContent-Type: text/plain; charset=utf-8\r\n\r\n");
  CHECK(big.resize(kMax + 1));
  big.close();
  CHECK(QFileInfo(dir + "/huge.eml").size() == kMax + 1);
  EmlFolderSource src(dir);
  const FetchResult res = src.fetchSince(0, FolderPolicy());
  CHECK(res.ok());
  CHECK(res.mails.size() == 1);
  CHECK(res.mails.size() == 1 &&
        res.mails.first().subject.contains(QStringLiteral("월요")));
  return 0;
}

// C-2: 앱 시작 시 자기 접두사의 오래된 스냅샷 임시 파일만 지운다.
int runSnapshotCleanupTest() {
  QTemporaryDir tmp;
  CHECK(tmp.isValid());
  const QString bk = tmp.path() + "/backup";
  const QString dbDir = bk + "/db";
  QDir().mkpath(dbDir);
  const qint64 now = QDateTime::currentMSecsSinceEpoch();
  const qint64 old = now - 2LL * 3600 * 1000;
  writeFile(dbDir + "/sol-mail-snapshot.sqlite.tmp-111-1", "stale", old);
  writeFile(dbDir + "/sol-mail-snapshot.sqlite.tmp-222-2", "fresh", now);
  writeFile(dbDir + "/other-app.tmp-1", "keep", old);
  writeFile(dbDir + "/sol-mail-snapshot.sqlite", "snap", old);
  const int removed = BackupService::cleanupStaleSnapshotTemps(bk, now);
  CHECK(removed == 1);
  CHECK(!QFile::exists(dbDir + "/sol-mail-snapshot.sqlite.tmp-111-1"));
  CHECK(QFile::exists(dbDir + "/sol-mail-snapshot.sqlite.tmp-222-2"));
  CHECK(QFile::exists(dbDir + "/other-app.tmp-1"));
  CHECK(QFile::exists(dbDir + "/sol-mail-snapshot.sqlite"));
  return 0;
}

// 첨부 캐시에 0바이트 잔재가 있으면 재사용하지 않고 실제 내용을 다시 쓴다.
int runZeroByteCacheTest() {
  QTemporaryDir tmp;
  CHECK(tmp.isValid());
  const QString root = tmp.path() + "/attachments";
  AttachmentStore store(root);
  const QByteArray data("attachment payload bytes");
  const qint64 sentAt = QDateTime::currentMSecsSinceEpoch();
  const QString sha = sha256util::sha256Hex(data);
  const QString ym = QDateTime::fromMSecsSinceEpoch(sentAt)
                         .toString(QStringLiteral("yyyy/MM"));
  QDir().mkpath(root + "/" + ym);
  writeFile(root + "/" + ym + "/" + sha.left(16) + "_a.bin", QByteArray(),
            sentAt);
  const StoredAttachment s1 = store.store(data, QStringLiteral("a.bin"),
                                          sentAt);
  CHECK(!s1.reused);
  CHECK(s1.relPath.endsWith(QStringLiteral("a.bin")));
  QFile f(store.absolutePath(s1.relPath));
  CHECK(f.open(QIODevice::ReadOnly));
  CHECK(f.readAll() == data);
  const StoredAttachment s2 = store.store(data, QStringLiteral("a.bin"),
                                          sentAt);
  CHECK(s2.reused);
  return 0;
}

}  // namespace

int runBackupResilienceTests() {
  runEmlSizeLimitTest();
  runSnapshotCleanupTest();
  runZeroByteCacheTest();
  return g_failures;
}
