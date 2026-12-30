#include "ui/WorkDirLabel.h"

#include <QAction>
#include <QDesktopServices>
#include <QDir>
#include <QFileDialog>
#include <QFileInfo>
#include <QFontMetrics>
#include <QMenu>
#include <QUrl>

namespace {
constexpr int kMaxTextWidth = 360;
}

WorkDirButton::WorkDirButton(QWidget* parent) : QToolButton(parent) {
  setObjectName(QStringLiteral("workDirBtn"));
  setCursor(Qt::PointingHandCursor);
  setFocusPolicy(Qt::NoFocus);
  setAutoRaise(true);
  connect(this, &QToolButton::clicked, this, &WorkDirButton::showMenu);
  setWorkDir(QString());
}

void WorkDirButton::setWorkDir(const QString& path) {
  m_path = path.trimmed();
  if (m_path.isEmpty()) {
    setText(QStringLiteral("작업 폴더 없음"));
    setToolTip(QStringLiteral("클릭해서 작업 폴더 선택"));
    return;
  }
  const QFontMetrics fm(font());
  const QString full = QStringLiteral("📁 ") + m_path;
  setText(fm.elidedText(full, Qt::ElideLeft, kMaxTextWidth));
  setToolTip(m_path + QStringLiteral("\n클릭: 폴더 열기 / 변경"));
}

void WorkDirButton::showMenu() {
  QMenu menu(this);
  const QFileInfo fi(m_path);
  QAction* openAct = menu.addAction(QStringLiteral("폴더 열기"));
  openAct->setEnabled(!m_path.isEmpty() && fi.exists());
  QAction* changeAct = menu.addAction(QStringLiteral("폴더 변경…"));
  QAction* chosen = menu.exec(mapToGlobal(QPoint(0, height())));
  if (chosen == openAct) {
    QDesktopServices::openUrl(QUrl::fromLocalFile(m_path));
    return;
  }
  if (chosen == changeAct) {
    chooseDir();
  }
}

void WorkDirButton::chooseDir() {
  const QString start =
      QFileInfo(m_path).isDir() ? m_path : QDir::currentPath();
  const QString dir = QFileDialog::getExistingDirectory(
      this, QStringLiteral("작업 폴더 선택"), start);
  if (!dir.isEmpty()) {
    emit workDirChangeRequested(dir);
  }
}
