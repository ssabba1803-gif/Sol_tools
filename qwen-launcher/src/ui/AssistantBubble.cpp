#include "ui/AssistantBubble.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QTimer>
#include <QToolButton>
#include <QVBoxLayout>

#include "core/InlineMarkdown.h"
#include "core/MarkdownBlocks.h"
#include "ui/CodeBlock.h"

namespace {
constexpr qint64 kRebuildMs = 180;  // stream re-render throttle (150-250ms)
}  // namespace

AssistantBubble::AssistantBubble(QWidget* parent) : QFrame(parent) {
  setObjectName(QStringLiteral("assistantBubble"));
  setAttribute(Qt::WA_StyledBackground, true);
  setMinimumWidth(120);
  auto* lay = new QVBoxLayout(this);
  lay->setContentsMargins(13, 10, 13, 8);
  lay->setSpacing(8);
  m_body = new QVBoxLayout();
  m_body->setContentsMargins(0, 0, 0, 0);
  m_body->setSpacing(8);
  lay->addLayout(m_body);
  auto* footRow = new QHBoxLayout();
  footRow->setContentsMargins(0, 0, 0, 0);
  footRow->setSpacing(6);
  m_footer = new QLabel(this);
  m_footer->setObjectName(QStringLiteral("streamFooter"));
  footRow->addWidget(m_footer);
  footRow->addStretch(1);
  m_stop = new QToolButton(this);
  m_stop->setObjectName(QStringLiteral("bubbleStopBtn"));
  m_stop->setText(QStringLiteral("■"));
  m_stop->setToolTip(QStringLiteral("중단 (Esc)"));
  m_stop->setCursor(Qt::PointingHandCursor);
  m_stop->setFocusPolicy(Qt::NoFocus);
  footRow->addWidget(m_stop);
  connect(m_stop, &QToolButton::clicked, this, &AssistantBubble::stopClicked);
  lay->addLayout(footRow);
  m_timer.start();
  m_lastRebuild.start();
  m_tick = new QTimer(this);
  m_tick->setInterval(80);
  connect(m_tick, &QTimer::timeout, this, &AssistantBubble::onTick);
  m_tick->start();
}
void AssistantBubble::setThinking(bool on) { m_thinking = on; }
void AssistantBubble::setZoomPx(int bodyPx) {
  const int v = qMax(9, bodyPx - 1);
  const bool same = v == m_codePx;
  m_codePx = v;
  if (!same) {
    rebuild();
  }
}
void AssistantBubble::appendText(const QString& delta) {
  m_text += delta;
  m_dirty = true;
}
void AssistantBubble::setFullText(const QString& text) {
  m_text = text;
  m_dirty = true;
  rebuild();
}
void AssistantBubble::finalize(bool aborted, bool error) {
  m_streaming = false;
  m_aborted = aborted;
  m_error = error;
  m_tick->stop();
  if (m_stop) m_stop->setVisible(false);
  rebuild();
}
void AssistantBubble::onTick() {
  if (m_dirty && m_lastRebuild.elapsed() >= kRebuildMs) {
    updateIncremental();
    return;
  }
  updateFooter();
}
void AssistantBubble::updateIncremental() {
  const QVector<MdBlock> blocks = md::splitBlocks(m_text);
  const int n = int(blocks.size());
  const bool sameCount = n == m_renderedBlocks && n > 0;
  const bool textTail = sameCount && !blocks.last().code && m_lastLabel;
  if (textTail) {
    m_lastLabel->setText(md::inlineHtml(blocks.last().text));
    m_dirty = false;
    m_lastRebuild.restart();
    updateFooter();
    return;
  }
  rebuild();
}
void AssistantBubble::rebuild() {
  m_dirty = false; m_lastRebuild.restart();
  m_lastLabel = nullptr;
  while (QLayoutItem* item = m_body->takeAt(0)) {
    if (QWidget* w = item->widget()) {
      w->deleteLater();
    }
    delete item;
  }
  const QVector<MdBlock> blocks = md::splitBlocks(m_text);
  m_renderedBlocks = int(blocks.size());
  for (const MdBlock& b : blocks) {
    if (b.code) {
      m_body->addWidget(new CodeBlock(b.text, b.lang, m_codePx, this));
      continue;
    }
    auto* lbl = new QLabel(md::inlineHtml(b.text), this);
    lbl->setObjectName(QStringLiteral("assistantText"));
    lbl->setTextFormat(Qt::RichText);
    lbl->setWordWrap(true);
    lbl->setTextInteractionFlags(Qt::TextSelectableByMouse);
    lbl->setStyleSheet(QStringLiteral("background:transparent;"));
    m_body->addWidget(lbl);
    m_lastLabel = lbl;
  }
  if (blocks.isEmpty()) {
    auto* empty = new QLabel(m_streaming ? QStringLiteral("…")
                                         : QStringLiteral("(응답 없음)"),
                             this);
    empty->setObjectName(QStringLiteral("streamFooter"));
    m_body->addWidget(empty);
  }
  updateFooter();
}
void AssistantBubble::updateFooter() {
  const QString secs = QString::number(m_timer.elapsed() / 1000.0, 'f', 1);
  const QString think = m_thinking ? QStringLiteral("Thinking ON")
                                   : QStringLiteral("Thinking OFF");
  if (m_error) {
    m_footer->setText(QStringLiteral("● 오류"));
    return;
  }
  if (m_aborted) {
    m_footer->setText(QStringLiteral("● 중단됨 · %1s").arg(secs));
    return;
  }
  if (m_streaming) {
    m_footer->setText(
        QStringLiteral("● 스트리밍 중 · %1s · %2").arg(secs, think));
    return;
  }
  m_footer->setText(QStringLiteral("완료 · %1s · %2").arg(secs, think));
}
