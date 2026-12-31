#include "ui/MailPopupWindow.h"

#include <QCloseEvent>
#include <QHBoxLayout>
#include <QLabel>
#include <QKeyEvent>
#include <QMouseEvent>
#include <QPushButton>
#include <QToolButton>
#include <QVBoxLayout>
#include <QWindow>

#include "ui/MailPreview.h"
#include "ui/WindowFrameNative.h"

MailPopupWindow::MailPopupWindow(QWidget* parent) : QWidget(parent) {
  setWindowFlag(Qt::Window, true);
  setWindowFlag(Qt::FramelessWindowHint, true);
  setObjectName(QStringLiteral("mailPopup"));
  setAttribute(Qt::WA_StyledBackground, true);
  setWindowTitle(QStringLiteral("Sol Mail — 메일"));
  resize(920, 720);
  setMinimumSize(520, 420);
  auto* outer = new QVBoxLayout(this);
  outer->setContentsMargins(0, 0, 0, 0);
  outer->setSpacing(0);
  m_bar = new QWidget(this);
  m_bar->setObjectName(QStringLiteral("popupBar"));
  m_bar->setFixedHeight(34);
  auto* hb = new QHBoxLayout(m_bar);
  hb->setContentsMargins(12, 2, 6, 2);
  hb->setSpacing(6);
  m_title = new QLabel(QStringLiteral("메일"), m_bar);
  m_title->setObjectName(QStringLiteral("popupTitle"));
  m_title->setTextInteractionFlags(Qt::TextSelectableByMouse);
  hb->addWidget(m_title, 1);
  m_closeBtn = new QToolButton(m_bar);
  m_closeBtn->setObjectName(QStringLiteral("closeWinBtn"));
  m_closeBtn->setText(QStringLiteral("×"));
  m_closeBtn->setCursor(Qt::PointingHandCursor);
  hb->addWidget(m_closeBtn);
  outer->addWidget(m_bar);
  m_preview = new MailPreview(this);
  outer->addWidget(m_preview, 1);
  connect(m_closeBtn, &QToolButton::clicked, this, &QWidget::close);
  connect(m_preview, &MailPreview::showImagesRequested, this,
          &MailPopupWindow::showImagesRequested);
  m_preview->modeButton()->hide();
  m_bar->installEventFilter(this);
  m_frame = new WindowFrameNative(this, {QStringLiteral("popupBar")});
  Q_UNUSED(m_frame);
}

void MailPopupWindow::setMail(const MailDetail& detail,
                              const QHash<QString, QString>& cidFiles,
                              const QString& attachmentsRoot) {
  m_mailId = detail.row.id;
  const QString subject = detail.row.subject.trimmed();
  m_title->setText(subject.isEmpty() ? QStringLiteral("(제목 없음)")
                                     : subject);
  m_preview->setMail(detail, cidFiles, attachmentsRoot);
  setWindowTitle(subject.isEmpty() ? QStringLiteral("Sol Mail — 메일")
                                   : QStringLiteral("Sol Mail — ") + subject);
}

void MailPopupWindow::closeEvent(QCloseEvent* e) {
  emit closed(m_mailId);
  QWidget::closeEvent(e);
}

// Esc closes the popup window (Outlook habit).
void MailPopupWindow::keyPressEvent(QKeyEvent* e) {
  if (e->key() == Qt::Key_Escape) {
    close();
    return;
  }
  QWidget::keyPressEvent(e);
}

bool MailPopupWindow::eventFilter(QObject* obj, QEvent* e) {
  const bool press = e->type() == QEvent::MouseButtonPress;
  const bool drag = obj == m_bar && press && windowHandle() &&
                    static_cast<QMouseEvent*>(e)->button() == Qt::LeftButton;
  if (!drag) {
    return QWidget::eventFilter(obj, e);
  }
  windowHandle()->startSystemMove();
  return true;
}
