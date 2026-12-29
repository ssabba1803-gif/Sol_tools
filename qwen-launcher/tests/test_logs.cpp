#include <QDir>
#include <QFile>
#include <QTemporaryDir>

#include "Check.h"
#include "core/FolderLogScanner.h"
#include "core/LogExtractor.h"
#include "core/PathDetector.h"

static void writeFile(const QString& path, const QByteArray& data) {
  QDir().mkpath(QFileInfo(path).absolutePath());
  QFile f(path);
  if (!f.open(QIODevice::WriteOnly)) {
    return;
  }
  f.write(data);
}

static QByteArray makeLog(int lines) {
  QByteArray d;
  for (int i = 1; i <= lines; ++i) {
    if (i == 500) {
      d += "ERROR: [Synth 8-439] module 'foo' not found\n";
    }
    if (i == 2200) {
      d += "CRITICAL WARNING: [Timing 38-282] clock period too small\n";
    }
    if (i == 4900) {
      d += "ERROR: [Place 30-574] Multiple drivers on net 'rstn'\n";
    }
    if (i % 1000 != 500) {
      d += "INFO: processing step " + QByteArray::number(i) +
           " elapsed 12.5us\n";
    }
  }
  return d;
}

int main(int argc, char** argv) {
  QCoreApplication app(argc, argv);

  // Pattern recognition (Vivado / simulator error lines).
  CHECK(logx::isErrorLine(QStringLiteral("ERROR: [Synth 8-439] x")));
  CHECK(logx::isErrorLine(QStringLiteral("CRITICAL WARNING: [Timing]")));
  CHECK(logx::isErrorLine(QStringLiteral("FATAL: crash")));
  CHECK(logx::isErrorLine(QStringLiteral("x_tb.sv(12): *E,UNDEF")));
  CHECK(logx::isErrorLine(QStringLiteral("Error-1234: bad")));
  CHECK(logx::isErrorLine(QStringLiteral("Syntax error near token")));
  CHECK(logx::isErrorLine(QStringLiteral("Undefined signal 'a'")));
  CHECK(logx::isErrorLine(QStringLiteral("Multiple drivers on net")));
  CHECK(!logx::isErrorLine(QStringLiteral("INFO: all good 0 errors")));
  CHECK(!logx::isErrorLine(QStringLiteral("WARNING: unused signal")));

  QTemporaryDir tmp;
  const QString root = tmp.path();
  const QString logA = root + "/cam_sim/run1/sim.log";
  const QString rpt = root + "/cam_sim/run1/vivado.rpt";
  const QString jou = root + "/cam_sim/run2/run.jou";
  const QString clean = root + "/cam_sim/run1/clean.log";
  const QString txt = root + "/cam_sim/readme.txt";
  writeFile(logA, makeLog(6000));
  writeFile(rpt, "INFO ok\nCRITICAL WARNING: [Timing 38-282] slack\nINFO\n");
  writeFile(jou, "INFO start\nFATAL: license lost\nINFO end\n");
  writeFile(clean, "INFO nothing wrong\nINFO still fine\n");
  writeFile(txt, "ERROR: should be ignored (not a log ext)\n");

  // Single file extraction: hit count, context +-3, line numbers.
  const LogExcerpt ex = logx::extractFile(logA);
  CHECK(ex.exists);
  CHECK(ex.totalLines == 5997);
  CHECK(ex.hits == 3);
  CHECK(ex.text.contains(QStringLiteral("500| ERROR")));
  CHECK(ex.text.contains(QStringLiteral("497| INFO")));
  CHECK(ex.text.contains(QStringLiteral("503| INFO")));
  CHECK(!ex.text.contains(QStringLiteral("504| INFO")));
  CHECK(ex.text.contains(QStringLiteral("CRITICAL WARNING")));
  CHECK(ex.text.size() < 4000);

  // Compression: ~12MB log in -> only a few KB out.
  const QByteArray big = makeLog(300000);
  CHECK(big.size() > 10 * 1024 * 1024);
  int totalLines = 0;
  int hits = 0;
  const QString small = logx::buildExcerpt(big, "big.log", 60, 4000,
                                           &totalLines, &hits);
  CHECK(totalLines == 299703);
  CHECK(hits == 3);
  CHECK(small.size() < 4500);
  CHECK(small.size() > 50);

  // Non-existent file -> friendly text, exists false.
  const LogExcerpt missing = logx::extractFile(root + "/nope.log");
  CHECK(!missing.exists);
  CHECK(missing.text.contains(QStringLiteral("찾을 수 없습니다")));

  // extractText works on make output strings too.
  const LogExcerpt fromText =
      logx::extractText(QStringLiteral("ok\nError-5: no rule\nok\n"), 10,
                        500);
  CHECK(fromText.hits == 1);
  CHECK(fromText.text.contains(QStringLiteral("Error-5")));

  // Folder scan: only *.log/*.rpt/*.jou, sorted by hits, missing friendly.
  const FolderScanResult scan = logx::scanFolder(root + "/cam_sim");
  CHECK(scan.exists);
  CHECK(scan.filesScanned == 4);
  CHECK(scan.filesWithErrors == 3);
  CHECK(scan.totalHits == 5);
  CHECK(scan.report.contains(QStringLiteral("sim.log")));
  CHECK(scan.report.contains(QStringLiteral("파일 4개 · 에러 파일 3개")));
  CHECK(!scan.report.contains(QStringLiteral("readme.txt")));
  const FolderScanResult noDir = logx::scanFolder(root + "/does_not_exist");
  CHECK(!noDir.exists);
  CHECK(noDir.error.contains(QStringLiteral("찾을 수 없습니다")));

  // Folder path auto-detection in a message.
  const QString msg = QStringLiteral(
      "로그 좀 봐줘 /home/sol/work/cam_sim 그리고 Z:\\sim\\run1 도 "
      "\\\\server\\share\\run2. 확인해줘");
  const QStringList found = paths::findFolderPaths(msg);
  CHECK(found.contains(QStringLiteral("/home/sol/work/cam_sim")));
  CHECK(found.contains(QStringLiteral("Z:\\sim\\run1")));
  CHECK(found.contains(QStringLiteral("\\\\server\\share\\run2")));
  CHECK(found.size() == 3);
  CHECK(paths::findFolderPaths(QStringLiteral("그냥 질문이야")).isEmpty());

  return finishTest("sol_logs_tests");
}
