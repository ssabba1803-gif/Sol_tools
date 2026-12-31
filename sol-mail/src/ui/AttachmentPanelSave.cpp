#include "ui/AttachmentPanel.h"

#include <QDesktopServices>
#include <QDir>
#include <QLabel>
#include <QLayout>
#include <QPushButton>
#include <QStandardPaths>
#include <QUrl>

#include "core/AttachmentSave.h"

namespace {

QString resolveDownloadDir(const QString& override) {
  if (!override.trimmed().isEmpty()) {
    return override.trimmed();
  }
  const QString dir =
      QStandardPaths::writableLocation(QStandardPaths::DownloadLocation);
  if (!dir.trimmed().isEmpty()) {
    return dir;
  }
  return QDir(QDir::homePath()).filePath(QStringLiteral("Downloads"));
}

void setNoticeRow(QLabel* label, QPushButton* btn, const QString& text,
                  bool showButton) {
  label->setText(text);
  label->setToolTip(text);
  label->setVisible(true);
  btn->setVisible(showButton);
}

}  // namespace

// v1.4 "전체 저장": writes this mail's visible attachments into the Windows
// Downloads folder (never overwriting; "name (1).ext" numbering) and shows
// "N개 저장됨 · <폴더>" with a 폴더 열기 button.
void AttachmentPanel::onSaveAllClicked() {
  const QString dir = resolveDownloadDir(m_downloadDir);
  const attachsave::SaveResult r =
      attachsave::saveAll(m_items, m_root, dir, m_bodyHtml);
  if (!r.error.isEmpty() && r.saved == 0) {
    showNotice(r.error, false);
    return;
  }
  m_lastDir = QDir::toNativeSeparators(dir);
  QString msg = QStringLiteral("%1개 저장됨 · %2").arg(r.saved).arg(m_lastDir);
  if (r.failed > 0) {
    msg += QStringLiteral(" (실패 %1)").arg(r.failed);
  }
  showNotice(msg, r.saved > 0);
  emit savedAll(r.saved, m_lastDir);
}

// The notice row only exists after a save, so the panel asks its layout for
// the new height right away (otherwise the last line is clipped).
void AttachmentPanel::showNotice(const QString& text, bool showFolder) {
  setNoticeRow(m_notice, m_openBtn, text, showFolder);
  updateGeometry();
  QLayout* outer = layout();
  if (outer) {
    outer->activate();
  }
}

void AttachmentPanel::onOpenFolderClicked() {
  if (m_lastDir.trimmed().isEmpty()) {
    return;
  }
  QDesktopServices::openUrl(QUrl::fromLocalFile(m_lastDir));
}
