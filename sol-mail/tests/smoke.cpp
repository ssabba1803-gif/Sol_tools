#include <QApplication>
#include <QDir>
#include <QLabel>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QTemporaryDir>
#include <QTreeWidget>
#include <iostream>

#include "Check.h"
#include "SmokeUtil.h"
#include "core/AppPaths.h"
#include "core/MailDatabase.h"
#include "ui/AttachmentPanel.h"
#include "ui/FolderSidebar.h"
#include "ui/MailListView.h"
#include "ui/MailPreview.h"
#include "ui/MailTextBrowser.h"
#include "ui/MainWindow.h"
#include "ui/SettingsDrawer.h"
#include "ui/Theme.h"
using namespace smokeutil;

int main(int argc, char** argv) {
  installHandler();
  QApplication app(argc, argv);
  app.setOrganizationName(QStringLiteral("SolMail"));
  app.setApplicationName(QStringLiteral("SolMail"));
  QFont font = app.font();
  font.setFamilies({QStringLiteral("Pretendard"),
                    QStringLiteral("Noto Sans KR"),
                    QStringLiteral("Noto Sans CJK KR"),
                    QStringLiteral("Malgun Gothic")});
  font.setPointSize(10);
  app.setFont(font);
  app.setStyleSheet(theme::appStyle());
  const QString outDir =
      argc > 1 ? QString::fromLocal8Bit(argv[1])
               : QDir(QDir(QStringLiteral(SOL_SOURCE_DIR))
                          .filePath(QStringLiteral("..")))
                     .filePath(QStringLiteral("scratch/sol_mail/smoke"));
  QDir().mkpath(outDir);
  int failures = 0;
  auto check = [&failures](bool c, const char* what) {
    if (!c) {
      ++failures;
      std::cerr << "SMOKE FAIL: " << what << "\n";
    }
  };
  QTemporaryDir tmp;
  const QString dataDir = tmp.path() + "/data", emlDir = tmp.path() + "/eml";
  const qint64 now = prepareSamples(emlDir);
  const qint64 idImportant =
      seedDatabase(dataDir, emlDir, tmp.path() + "/backup", now);
  check(idImportant > 0, "important id found");

  MainWindow w(dataDir);
  w.resize(1460, 900);
  w.show();
  pump(300);
  check(w.listMode() == ListMode::ByPriority, "default list mode ai");
  check(w.sidebar()->tree()->topLevelItemCount() == 2, "sidebar 2 sections");
  check(w.sidebar()->serverRoot()->childCount() >= 2, "server folders");
  check(w.sidebar()->backupRoot()->childCount() == 5, "backup ai folders");
  const QStringList ai = w.listView()->sectionTitles();
  std::cout << "ai sections: " << ai.join(" | ").toStdString() << "\n";
  check(ai.contains(QStringLiteral("🔴 지금 볼 것")), "ai section now");
  check(ai.contains(QStringLiteral("🟡 대기 중")), "ai section waiting");
  check(ai.contains(QStringLiteral("⚪ 참고 · 공지")), "ai section info");
  w.listView()->selectMail(idImportant);
  pump(300);
  check(w.preview()->darkMode(), "preview dark default");
  check(w.preview()->blockedExternalCount() == 1, "external image blocked");
  check(w.preview()->imageButton()->isVisible(), "show-images button");
  check(w.preview()->attachmentPanel()->chipCount() == 4, "4 attachments");
  check(w.preview()->attachmentPanel()->titleLabel()->text() ==
            QStringLiteral("첨부 4"), "attach title");
  check(w.grab().save(outDir + "/01_main_dark_preview.png"), "shot1 save");

  w.preview()->setDarkMode(false);
  pump(250);
  check(!w.preview()->darkMode(), "light mode");
  check(w.preview()->browser()->property("light").toBool(), "browser light");
  check(w.preview()->modeButton()->text() == QStringLiteral("다크"),
        "mode button text");
  check(w.grab().save(outDir + "/02_light_original_toggle.png"), "shot2 save");
  w.preview()->setDarkMode(true);
  pump(150);
  QPushButton* logChip = w.preview()->attachmentPanel()->chipForName(
      QStringLiteral("timing_log.txt"));
  check(logChip != nullptr, "log chip exists");
  if (logChip) {
    logChip->click();
    pump(60);
    check(w.preview()->attachmentPanel()->viewer()->isVisible(),
          "text viewer visible");
    check(w.preview()->attachmentPanel()->viewer()->toPlainText().contains(
              QStringLiteral("setup violation")),
          "text viewer content");
  }
  QPushButton* imgChip = w.preview()->attachmentPanel()->chipForName(
      QStringLiteral("wave_zoom.png"));
  check(imgChip != nullptr, "image chip exists");
  if (imgChip) {
    imgChip->click();
    pump(60);
    check(w.preview()->attachmentPanel()->imageView()->isVisible(),
          "image viewer visible");
  }

  w.setListMode(ListMode::ByDate);
  pump(250);
  const QStringList ds = w.listView()->sectionTitles();
  std::cout << "date sections: " << ds.join(" | ").toStdString() << "\n";
  check(ds.contains(QStringLiteral("오늘")), "date today");
  check(ds.contains(QStringLiteral("어제")), "date yesterday");
  check(ds.size() >= 3, "date section count");
  w.listView()->selectMail(idImportant);
  pump(200);
  check(w.grab().save(outDir + "/04_date_group_mode.png"), "shot4 save");

  w.setListMode(ListMode::ByPriority);
  pump(150);
  w.showDrawer(true);
  w.drawer()->setTab(0);
  w.drawer()->setAccountStatus(true,
                               QStringLiteral(".eml 폴더 연결 OK — 메일 5개"));
  pump(250);
  check(w.drawer()->isVisible() && w.drawer()->tabCount() == 3, "drawer 3tabs");
  check(w.drawer()->tabButton(0)->text() == QStringLiteral("메일 계정"),
        "tab1 title");
  check(w.drawer()->tabButton(1)->text() == QStringLiteral("AI (LLM)"),
        "tab2 title");
  check(w.drawer()->tabButton(2)->text() == QStringLiteral("백업 · 정리"),
        "tab3 title");
  check(w.grab().save(outDir + "/03_settings_3tabs.png"), "shot3 save");
  w.showDrawer(false);
  pump(100);

  std::cout << "smoke: failures=" << failures
            << " qt_warnings=" << g_qtWarnings.size() << "\n";
  check(g_qtWarnings.isEmpty(), "zero Qt warnings");
  for (const QString& s2 : {QStringLiteral("01_main_dark_preview.png"),
                            QStringLiteral("02_light_original_toggle.png"),
                            QStringLiteral("03_settings_3tabs.png"),
                            QStringLiteral("04_date_group_mode.png")}) {
    std::cout << "shot: " << (outDir + "/" + s2).toStdString() << "\n";
  }
  return failures == 0 ? 0 : 1;
}
