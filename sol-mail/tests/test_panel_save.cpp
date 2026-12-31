#include <QApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QLabel>
#include <QPushButton>

#include "Check.h"
#include "core/AttachmentSave.h"
#include "ui/AttachmentPanel.h"

namespace savefix {

QVector<AttachmentRow> sampleRows(const QString& root);
const QString kInlineBody = QStringLiteral("<img src=\"cid:cid1\">");

void panelCases(const QString& base) {
  const QString root = base + "/root";
  const QString dest = base + "/panel_dl";
  AttachmentPanel panel;
  panel.setDownloadDir(dest);
  panel.setAttachments(sampleRows(root), root,
                       kInlineBody);
  CHECK(panel.chipCount() == 3);
  CHECK(panel.saveAllButton() != nullptr && panel.saveAllButton()->isEnabled());
  CHECK(panel.saveAllButton()->text() == QStringLiteral("전체 저장"));
  int signalSaved = 0;
  QString signalDir;
  QObject::connect(&panel, &AttachmentPanel::savedAll,
                   [&](int n, const QString& dir) {
                     signalSaved = n;
                     signalDir = dir;
                   });
  panel.show();
  pump(40);
  panel.saveAllButton()->click();
  pump(40);
  CHECK(signalSaved == 3);
  CHECK(signalDir == QDir::toNativeSeparators(dest));
  CHECK(panel.noticeLabel()->isVisible());
  CHECK(panel.noticeLabel()->text().contains(QStringLiteral("3개 저장됨")));
  CHECK(panel.noticeLabel()->text().contains(signalDir));
  CHECK(panel.openFolderButton()->isVisible());
  CHECK(QFileInfo::exists(dest + "/report.txt"));
  CHECK(QFileInfo::exists(dest + "/report (1).txt"));
  CHECK(QFileInfo::exists(dest + "/big.log"));
  // Clearing a mail hides the notice and disables the button.
  panel.clearAttachments();
  CHECK(!panel.saveAllButton()->isEnabled());
  CHECK(panel.noticeLabel()->isHidden());
  CHECK(panel.chipCount() == 0);
}

}  // namespace savefix
