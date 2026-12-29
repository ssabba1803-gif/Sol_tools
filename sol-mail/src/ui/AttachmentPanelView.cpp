#include "ui/AttachmentPanel.h"

#include <QDesktopServices>
#include <QDir>
#include <QFileInfo>
#include <QHBoxLayout>
#include <QLabel>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QUrl>

#include "core/AttachmentKinds.h"
#include "core/AttachmentPolicy.h"

void AttachmentPanel::showMessage(const QString& msg) {
  m_viewer->setPlainText(msg);
  m_viewer->show();
  m_image->hide();
}

void AttachmentPanel::showTextFile(const QString& absPath) {
  bool truncated = false;
  QString text = readTextHead(absPath, 65536, &truncated);
  if (truncated) {
    text += QStringLiteral("\n… (이하 생략)");
  }
  if (text.isEmpty()) {
    text = QStringLiteral("(빈 파일)");
  }
  m_viewer->setPlainText(text);
  m_viewer->show();
  m_image->hide();
}

void AttachmentPanel::showImageFile(const QString& absPath) {
  const QPixmap pix(absPath);
  if (pix.isNull()) {
    showMessage(QStringLiteral("(이미지를 표시할 수 없습니다)"));
    return;
  }
  m_image->setPixmap(pix.scaled(440, 104, Qt::KeepAspectRatio,
                                Qt::SmoothTransformation));
  m_image->show();
  m_viewer->hide();
}

void AttachmentPanel::onChipClicked() {
  auto* btn = qobject_cast<QPushButton*>(sender());
  const int idx = int(m_chips.indexOf(btn));
  if (idx < 0 || idx >= m_items.size()) {
    return;
  }
  const AttachmentRow a = m_items.at(idx);
  if (a.relPath.isEmpty()) {
    showMessage(QStringLiteral("첨부 파일 경로가 없습니다."));
    return;
  }
  const QString abs = QDir(m_root).filePath(a.relPath);
  if (!QFileInfo::exists(abs)) {
    showMessage(QStringLiteral("첨부 파일을 찾을 수 없습니다."));
    return;
  }
  if (a.compressed) {
    showMessage(QStringLiteral("압축된 첨부(.gz)입니다. 압축 해제 후 열 수 있습니다."));
    return;
  }
  if (isExecutableAttachment(a.name)) {
    showMessage(QStringLiteral(
        "실행 가능한 첨부(.exe/.bat/.cmd/.ps1 등)는 보안상 열지 않습니다 — "
        "필요하면 폴더에서 직접 확인하세요."));
    return;
  }
  const AttachKind kind = attachKind(a.name, a.mime);
  if (kind == AttachKind::Image && !attachmentOpenAllowed(a.name, a.mime)) {
    showMessage(QStringLiteral("허용되지 않는 첨부 형식입니다."));
    return;
  }
  if (kind == AttachKind::Image) {
    showImageFile(abs);
    return;
  }
  if (kind == AttachKind::Text) {
    showTextFile(abs);
    return;
  }
  // Documents are opened from a neutral temp copy after the policy check;
  // unknown types are never handed to the OS.
  QString tmpPath;
  QString err;
  if (!prepareAttachmentOpen(m_root, a, &tmpPath, &err)) {
    showMessage(err);
    return;
  }
  QDesktopServices::openUrl(QUrl::fromLocalFile(tmpPath));
  emit documentOpened(tmpPath);
}
