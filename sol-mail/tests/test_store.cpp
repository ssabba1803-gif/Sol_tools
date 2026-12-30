#include <QCoreApplication>
#include <QElapsedTimer>
#include <QFileInfo>
#include <QTemporaryDir>

#include "Check.h"
#include "StoreFixture.h"
#include "core/MailDatabase.h"
#include "core/MailImporter.h"
#include "core/SearchQuery.h"
#include "core/Sha256.h"

using namespace storefix;

int main(int argc, char** argv) {
  QCoreApplication app(argc, argv);
  QTemporaryDir tmp;
  CHECK(tmp.isValid());
  const QString attachRoot = tmp.path() + "/attachments";
  AttachmentStore store(attachRoot);
  MailDatabase db;
  QString err;
  CHECK(db.open(tmp.path() + "/mail.db", &err));

  const qint64 now = 1800000000000LL;
  const QByteArray shared(64 * 1024, 'S');
  RawMail m1 = mail("k1", "FPGA 타이밍 분석", "김과장", "kim@lgdisplay.com",
                    "서형솔 <ssabba@naver.com>", now - 1000, "INBOX",
                    "setup 타이밍 위반 보고 본문",
                    {att("shared.bin", shared), att("only1.txt", "one")});
  RawMail m2 = mail("k2", "주간 보고 자료", "서형솔", "ssabba@naver.com",
                    "박대리 <park@lgdisplay.com>", now - 2000, "Sent",
                    "xlsx 자료 첨부드립니다",
                    {att("shared.bin", shared), att("only2.txt", "two")});
  MailImporter imp(db, store);
  const ImportStats s1 = imp.importMail(m1, now);
  CHECK(s1.mailId > 0 && s1.newBlobs == 2 && s1.reusedBlobs == 0);
  const ImportStats s2 = imp.importMail(m2, now);
  CHECK(s2.mailId > s1.mailId && s2.newBlobs == 1 && s2.reusedBlobs == 1);
  const ImportStats s3 = imp.importMail(m2, now);
  CHECK(s3.duplicate && s3.mailId == -1);
  CHECK(db.countMails() == 2);
  CHECK(db.countBlobs() == 3);
  CHECK(db.countAttachmentLinks() == 4);
  CHECK(countFiles(attachRoot) == 3);
  const QString sha = sha256util::sha256Hex(shared);
  const BlobRow blob = db.blob(sha);
  CHECK(blob.sha256 == sha && blob.sizeBytes == shared.size());
  CHECK(QFileInfo::exists(store.absolutePath(blob.relPath)));
  CHECK(blob.relPath.startsWith(QStringLiteral("20")));

  MailQuery q;
  q.text = QStringLiteral("타이밍");
  CHECK(db.listMails(q).size() == 1 &&
        db.listMails(q).first().id == s1.mailId);
  q.text = QStringLiteral("only2");
  CHECK(db.listMails(q).size() == 1 &&
        db.listMails(q).first().id == s2.mailId);
  CHECK(buildFtsMatch(QStringLiteral("\" OR * ( ) NEAR")).isEmpty());
  CHECK(searchTokens(QStringLiteral("... --- !!! ,,,")).isEmpty());
  CHECK(buildFtsMatch(QStringLiteral("!!! --- ???")).isEmpty());
  const QStringList pt = searchTokens(QStringLiteral("회의 --- !!!"));
  CHECK(pt.size() == 1 && pt.first() == QStringLiteral("회의"));
  const QStringList pt2 = searchTokens(QStringLiteral("!!FPGA?? 123"));
  CHECK(pt2.size() == 2 && pt2.at(0) == QStringLiteral("!!FPGA??") &&
        pt2.at(1) == QStringLiteral("123"));

  // [보낸사람] / [받는사람] / 첨부 / 폴더 filters (Sent mail included).
  MailQuery f;
  f.to = QStringLiteral("박대리");
  const QVector<MailRow> sent = db.listMails(f);
  CHECK(sent.size() == 1 && sent.first().id == s2.mailId);
  CHECK(sent.first().folder == QStringLiteral("Sent"));
  f = MailQuery();
  f.from = QStringLiteral("김과장");
  CHECK(db.listMails(f).size() == 1 &&
        db.listMails(f).first().id == s1.mailId);
  f = MailQuery();
  f.folder = QStringLiteral("Sent");
  CHECK(db.listMails(f).size() == 1);
  f = MailQuery();
  f.hasAttach = true;
  CHECK(db.listMails(f).size() == 2);
  f = MailQuery();
  f.onlyIds = {s2.mailId};
  CHECK(db.listMails(f).size() == 1);
  f = MailQuery();
  f.afterMs = now - 1500;
  CHECK(db.listMails(f).size() == 1 && db.listMails(f).first().id == s1.mailId);
  // Folder filter: exact + subfolders, not unrelated substring matches.
  CHECK(imp.importMail(mail("k3", "sub", "김", "k@x", "me <m@x>",
                            now - 3000, "INBOX/2024", "b", {}), now)
            .mailId > 0);
  CHECK(imp.importMail(mail("k4", "other", "김", "k@x", "me <m@x>",
                            now - 3000, "OTHER/INBOX_bak", "b", {}), now)
            .mailId > 0);
  f = MailQuery();
  f.folder = QStringLiteral("INBOX");
  CHECK(db.listMails(f).size() == 2);
  f.folder = QStringLiteral("INBOX/2024");
  CHECK(db.listMails(f).size() == 1);

  db.updateClassification(
      s1.mailId, Classification{Priority::Now, "회신 필요", "FPGA", true}, 1);
  CHECK(db.priorityCounts().value(0) == 1);
  CHECK(db.folderCounts().value(QStringLiteral("INBOX")) == 1);
  CHECK(db.folderCounts().value(QStringLiteral("Sent")) == 1);
  f = MailQuery();
  f.priority = 0;
  CHECK(db.listMails(f).size() == 1);

  // Performance: 2,000 mails then FTS5 search must stay under 50ms.
  db.begin();
  for (int i = 0; i < 2000; ++i) {
    RawMail r = mail(QStringLiteral("bulk-%1").arg(i),
                     QStringLiteral("일일 보고 %1").arg(i),
                     QStringLiteral("발신자"), QStringLiteral("bulk@corp.com"),
                     QStringLiteral("수신자 <me@corp.com>"),
                     now - 100000 - i * 60, QStringLiteral("INBOX"),
                     QStringLiteral("공통키워드 본문 %1 세부 내용 FPGA 진행")
                         .arg(i));
    const qint64 id = db.insertMail(r, 0, now);
    db.setFts(id, r, {});
  }
  db.commit();
  CHECK(db.countMails() == 2004);
  MailQuery pq;
  pq.text = QStringLiteral("공통키워드");
  pq.limit = 500;
  QElapsedTimer t;
  t.start();
  const QVector<MailRow> hits = db.listMails(pq);
  const qint64 ms = t.elapsed();
  std::cout << "fts5 query ms=" << ms << " hits=" << hits.size() << "\n";
  CHECK(hits.size() == 500);
  CHECK(ms < 50);
  MailQuery pq2;
  pq2.text = QStringLiteral("공통키워드");
  pq2.limit = 500;
  pq2.folder = QStringLiteral("INBOX");
  t.restart();
  const QVector<MailRow> hits2 = db.listMails(pq2);
  const qint64 ms2 = t.elapsed();
  CHECK(hits2.size() == 500);
  CHECK(ms2 < 50);
  std::cout << "fts5+folder ms=" << ms2 << "\n";
  return finishTest("sol_store_tests");
}
