#include <QFile>
#include <QTemporaryDir>

#include "Check.h"
#include "core/SmartExcerpt.h"

int main(int argc, char** argv) {
  QCoreApplication app(argc, argv);
  CHECK(attachx::humanBytes(512) == QStringLiteral("512 B"));
  CHECK(attachx::humanBytes(2048) == QStringLiteral("2.0 KB"));
  CHECK(attachx::humanBytes(3 * 1024 * 1024) == QStringLiteral("3.0 MB"));
  CHECK(attachx::chipLabel(QStringLiteral("a.v"), 2048, false) ==
        QStringLiteral("📄 a.v (2.0 KB)"));
  const QString exLabel =
      attachx::chipLabel(QStringLiteral("big.txt"), 3 * 1024 * 1024, true);
  CHECK(exLabel.contains(QStringLiteral("원본 3.0 MB")));
  CHECK(exLabel.contains(QStringLiteral("핵심 구간 발췌")));

  QTemporaryDir dir;
  CHECK(dir.isValid());
  // Keyword scan over a temp file, capped by maxLines.
  const QString scanPath = dir.filePath(QStringLiteral("scan.txt"));
  {
    QFile f(scanPath);
    CHECK(f.open(QIODevice::WriteOnly));
    f.write("normal line\nERROR alpha\nWARN beta\nFAIL gamma\n");
    f.close();
  }
  {
    QFile f(scanPath);
    CHECK(f.open(QIODevice::ReadOnly));
    const QStringList hits =
        attachx::scanKeywordLines(f, 0, f.size(), 2, 64 * 1024);
    CHECK(hits.size() == 2);
    CHECK(hits.at(0).contains(QStringLiteral("ERROR alpha")));
    CHECK(hits.at(1).contains(QStringLiteral("WARN beta")));
  }

  // Large text file: head 6KB + middle error line + tail 6KB.
  const QString bigPath = dir.filePath(QStringLiteral("big.txt"));
  {
    QFile f(bigPath);
    CHECK(f.open(QIODevice::WriteOnly));
    QByteArray body;
    body += "HEAD-MARK first line\n";
    for (int i = 0; i < 700; ++i) {
      body += "filler line 0123456789 abcdefghij\n";
    }
    body += "ERROR blk_ram timing violation\n";
    for (int i = 0; i < 700; ++i) {
      body += "more filler 0123456789 abcdefghij\n";
    }
    body += "TAIL-MARK last line\n";
    f.write(body);
    f.close();
  }
  QString err;
  const SmartExcerpt ex = attachx::excerptFile(bigPath, &err);
  CHECK(err.isEmpty());
  CHECK(ex.ok && ex.excerpted);
  CHECK(ex.totalBytes > attachx::kEdgeBytes * 2);
  CHECK(ex.text.contains(QStringLiteral("===== 앞")));
  CHECK(ex.text.contains(QStringLiteral("HEAD-MARK")));
  CHECK(ex.text.contains(QStringLiteral("===== 뒤")));
  CHECK(ex.text.contains(QStringLiteral("TAIL-MARK")));
  CHECK(ex.text.contains(QStringLiteral("중간 생략")));
  CHECK(ex.text.contains(QStringLiteral("ERROR blk_ram timing violation")));
  CHECK(ex.text.size() > 12000);
  CHECK(ex.text.size() < 20000);
  // Missing file / over the 50MB cap.
  const SmartExcerpt missing =
      attachx::excerptFile(dir.filePath(QStringLiteral("nope.txt")), &err);
  CHECK(!missing.ok);
  CHECK(!err.isEmpty());
  const QString huge = dir.filePath(QStringLiteral("huge.bin"));
  {
    QFile f(huge);
    CHECK(f.open(QIODevice::WriteOnly));
    CHECK(f.resize(attachx::kMaxFileBytes + 1));
    f.close();
  }
  err.clear();
  const SmartExcerpt over = attachx::excerptFile(huge, &err);
  CHECK(!over.ok);
  CHECK(err.contains(QStringLiteral("50MB")));
  // Binary files are rejected instead of being decoded as text.
  const QString binPath = dir.filePath(QStringLiteral("data.bin"));
  {
    QFile f(binPath);
    CHECK(f.open(QIODevice::WriteOnly));
    f.write(QByteArray("\x00\x01\x02ERROR\x00", 9));
    f.close();
  }
  err.clear();
  const SmartExcerpt bin = attachx::excerptFile(binPath, &err);
  CHECK(!bin.ok && err.contains(QStringLiteral("바이너리")));
  // CP949 (EUC-KR) text decodes on Linux and Windows alike.
  const QString cpPath = dir.filePath(QStringLiteral("cp949.txt"));
  {
    QFile f(cpPath);
    CHECK(f.open(QIODevice::WriteOnly));
    QByteArray cp("\xBE\xC8\xB3\xE7", 4);
    cp += " line\n";
    f.write(cp);
    f.close();
  }
  err.clear();
  const SmartExcerpt cpEx = attachx::excerptFile(cpPath, &err);
  CHECK(cpEx.ok && cpEx.text.contains(QStringLiteral("안녕")));
  return finishTest("qwen_attach_tests");
}
