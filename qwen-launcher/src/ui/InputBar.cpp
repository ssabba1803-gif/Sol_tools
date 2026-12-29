#include "ui/InputBar.h"

#include <QHBoxLayout>
#include <QLayoutItem>
#include <QPushButton>
#include <QStyle>
#include <QTextDocument>
#include <QToolButton>
#include <QVBoxLayout>

#include "ui/InputEdit.h"

InputBar::InputBar(QWidget* parent) : QFrame(parent) {
  setObjectName(QStringLiteral("inputShell"));
  setAttribute(Qt::WA_StyledBackground, true);
  auto* outer = new QVBoxLayout(this);
  outer->setContentsMargins(12, 4, 12, 10);
  outer->setSpacing(6);

  m_chipRow = new QWidget(this);
  m_chipLay = new QHBoxLayout(m_chipRow);
  m_chipLay->setContentsMargins(4, 0, 4, 0);
  m_chipLay->setSpacing(6);
  m_chipLay->addStretch(1);
  m_chipRow->setVisible(false);
  outer->addWidget(m_chipRow);

  auto* frame = new QFrame(this);
  frame->setObjectName(QStringLiteral("inputFrame"));
  frame->setAttribute(Qt::WA_StyledBackground, true);
  auto* row = new QHBoxLayout(frame);
  row->setContentsMargins(10, 6, 8, 6);
  row->setSpacing(8);

  m_plus = new QToolButton(frame);
  m_plus->setObjectName(QStringLiteral("plusBtn"));
  m_plus->setText(QStringLiteral("+"));
  m_plus->setFixedSize(32, 32);
  m_plus->setToolTip(QStringLiteral("파일 첨부 · 로그/문서 (드래그&드롭도 가능)"));
  m_plus->setCursor(Qt::PointingHandCursor);
  m_plus->setFocusPolicy(Qt::NoFocus);
  row->addWidget(m_plus, 0, Qt::AlignBottom);

  m_edit = new InputEdit(frame);
  m_edit->setObjectName(QStringLiteral("inputEdit"));
  m_edit->setPlaceholderText(QStringLiteral(
      "메시지 입력... (응답 중에도 바로 전송 가능 · 파일 드래그&드롭)"));
  m_edit->setFrameShape(QFrame::NoFrame);
  m_edit->setMinimumHeight(30);
  m_edit->setMaximumHeight(110);
  row->addWidget(m_edit, 1);

  m_send = new QToolButton(frame);
  m_send->setObjectName(QStringLiteral("sendBtn"));
  m_send->setText(QStringLiteral("↑"));
  m_send->setFixedSize(36, 36);
  m_send->setToolTip(QStringLiteral("전송 (Enter)"));
  m_send->setCursor(Qt::PointingHandCursor);
  m_send->setFocusPolicy(Qt::NoFocus);
  row->addWidget(m_send, 0, Qt::AlignBottom);
  outer->addWidget(frame);

  m_edit->onSubmit = [this]() { requestSend(); };
  m_edit->onDrop = [this](const QStringList& p) { emit filesDropped(p); };
  connect(m_plus, &QToolButton::clicked, this, &InputBar::attachClicked);
  connect(m_send, &QToolButton::clicked, this, &InputBar::onSendClicked);
  connect(m_edit, &QPlainTextEdit::textChanged, this,
          &InputBar::adjustHeight);
}

void InputBar::onSendClicked() {
  if (m_busy && m_edit->toPlainText().trimmed().isEmpty()) {
    emit stopRequested();
    return;
  }
  requestSend();
}

void InputBar::requestSend() {
  const QString t = m_edit->toPlainText().trimmed();
  if (t.isEmpty()) {
    return;
  }
  emit sendRequested(t);
}

void InputBar::adjustHeight() {
  const int h = int(m_edit->document()->size().height()) + 14;
  m_edit->setFixedHeight(qBound(32, h, 110));
  refreshButton();
}

void InputBar::refreshButton() {
  const bool showStop =
      m_busy && m_edit->toPlainText().trimmed().isEmpty();
  const QString name = showStop ? QStringLiteral("stopBtn")
                                : QStringLiteral("sendBtn");
  if (m_send->objectName() != name) {
    m_send->setObjectName(name);
    m_send->style()->unpolish(m_send);
    m_send->style()->polish(m_send);
  }
  m_send->setText(showStop ? QStringLiteral("■") : QStringLiteral("↑"));
  m_send->setToolTip(showStop ? QStringLiteral("중단 (Esc)")
                              : QStringLiteral("전송 (Enter)"));
}

void InputBar::setBusy(bool busy) {
  if (m_busy == busy) {
    return;
  }
  m_busy = busy;
  refreshButton();
}

void InputBar::setAttachmentLabels(const QStringList& labels) {
  while (QLayoutItem* item = m_chipLay->takeAt(0)) {
    if (QWidget* w = item->widget()) {
      w->deleteLater();
    }
    delete item;
  }
  for (int i = 0; i < labels.size(); ++i) {
    auto* btn = new QPushButton(
        labels.at(i) + QStringLiteral("  ✕"), m_chipRow);
    btn->setObjectName(QStringLiteral("userAttach"));
    btn->setCursor(Qt::PointingHandCursor);
    btn->setFocusPolicy(Qt::NoFocus);
    connect(btn, &QPushButton::clicked, this,
            [this, i]() { emit attachmentRemoved(i); });
    m_chipLay->addWidget(btn);
  }
  m_chipLay->addStretch(1);
  m_chipRow->setVisible(!labels.isEmpty());
}

void InputBar::clear() {
  m_edit->clear();
  setAttachmentLabels({});
  adjustHeight();
}

QString InputBar::text() const { return m_edit->toPlainText(); }

void InputBar::focusInput() { m_edit->setFocus(); }
