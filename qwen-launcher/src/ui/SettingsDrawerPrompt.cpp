#include "ui/SettingsDrawer.h"

#include <QButtonGroup>
#include <QHBoxLayout>
#include <QLabel>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSpinBox>
#include <QVBoxLayout>

#include "core/PromptBuilder.h"

QWidget* SettingsDrawer::buildPromptSection() {
  auto* w = new QWidget(this);
  auto* v = new QVBoxLayout(w);
  v->setContentsMargins(0, 0, 0, 0);
  v->setSpacing(6);
  v->addWidget(makeLabel(
      QStringLiteral("일하는 방식 (응답 스타일 · 토큰 절약)")));

  auto* row = new QHBoxLayout();
  row->setSpacing(4);
  auto* group = new QButtonGroup(w);
  group->setExclusive(true);
  const QStringList names = {
      QStringLiteral("초간단"), QStringLiteral("RTL 디버그"),
      QStringLiteral("문서·메일 요약"), QStringLiteral("직접 입력")};
  for (int i = 0; i < 4; ++i) {
    auto* b = new QPushButton(names.at(i), w);
    b->setObjectName(QStringLiteral("presetBtn"));
    b->setCheckable(true);
    b->setCursor(Qt::PointingHandCursor);
    b->setFocusPolicy(Qt::NoFocus);
    group->addButton(b, i);
    row->addWidget(b);
    m_presetBtn[i] = b;
    connect(b, &QPushButton::clicked, this,
            [this, i]() { onPresetClicked(i); });
  }
  v->addLayout(row);

  m_prompt = new QPlainTextEdit(w);
  m_prompt->setObjectName(QStringLiteral("fieldText"));
  m_prompt->setFixedHeight(84);
  m_prompt->setPlaceholderText(
      QStringLiteral("직접 입력할 응답 스타일 지시문"));
  v->addWidget(m_prompt);
  connect(m_prompt, &QPlainTextEdit::textChanged, this,
          &SettingsDrawer::onPromptEdited);
  auto* hint = makeLabel(QStringLiteral(
      "프리셋 클릭 시 자동 입력 · 직접 수정하면 '직접 입력'으로 저장"));
  v->addWidget(hint);

  auto* turns = new QHBoxLayout();
  turns->addWidget(makeLabel(
      QStringLiteral("최근 대화 전송 수 (긴 대화 토큰 폭발 방지)")));
  turns->addStretch(1);
  m_historyTurns = new QSpinBox(w);
  m_historyTurns->setObjectName(QStringLiteral("field"));
  m_historyTurns->setRange(1, 100);
  m_historyTurns->setSuffix(QStringLiteral("턴"));
  m_historyTurns->setFixedWidth(82);
  turns->addWidget(m_historyTurns);
  v->addLayout(turns);
  return w;
}
