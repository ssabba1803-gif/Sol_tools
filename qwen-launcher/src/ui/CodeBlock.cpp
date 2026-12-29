#include "ui/CodeBlock.h"

#include <QApplication>
#include <QClipboard>
#include <QHBoxLayout>
#include <QLabel>
#include <QToolButton>
#include <QVBoxLayout>

#include "core/CodeHighlight.h"
#include "core/MarkdownBlocks.h"

CodeBlock::CodeBlock(const QString& code, const QString& lang, int fontPx,
                     QWidget* parent)
    : QFrame(parent), m_code(code), m_lang(lang), m_fontPx(fontPx) {
  setObjectName(QStringLiteral("codeBlock"));
  setAttribute(Qt::WA_StyledBackground, true);
  auto* lay = new QVBoxLayout(this);
  lay->setContentsMargins(10, 5, 8, 8);
  lay->setSpacing(4);

  auto* top = new QHBoxLayout();
  top->setContentsMargins(0, 0, 0, 0);
  auto* langLabel = new QLabel(lang, this);
  langLabel->setObjectName(QStringLiteral("codeLang"));
  top->addWidget(langLabel);
  top->addStretch(1);
  auto* copy = new QToolButton(this);
  copy->setObjectName(QStringLiteral("copyBtn"));
  copy->setText(QStringLiteral("⧉"));
  copy->setToolTip(QStringLiteral("코드 복사"));
  copy->setCursor(Qt::PointingHandCursor);
  copy->setFocusPolicy(Qt::NoFocus);
  top->addWidget(copy);
  lay->addLayout(top);

  m_body = new QLabel(this);
  m_body->setTextFormat(Qt::RichText);
  m_body->setTextInteractionFlags(Qt::TextSelectableByMouse);
  m_body->setWordWrap(true);
  lay->addWidget(m_body);
  render();

  connect(copy, &QToolButton::clicked, this, [this, copy]() {
    QApplication::clipboard()->setText(m_code);
    copy->setText(QStringLiteral("✓"));
    copy->setToolTip(QStringLiteral("복사됨"));
  });
}

void CodeBlock::setFontPx(int px) {
  if (px == m_fontPx) {
    return;
  }
  m_fontPx = px;
  render();
}

void CodeBlock::render() {
  const QString html =
      QStringLiteral(
          "<pre style=\"margin:0; font-family:'Consolas',"
          "'Noto Sans Mono CJK KR',monospace; font-size:%1px; "
          "color:#D4D4DC; line-height:132%%;\">%2</pre>")
          .arg(m_fontPx)
          .arg(md::highlightCode(m_code, m_lang));
  m_body->setText(html);
}
