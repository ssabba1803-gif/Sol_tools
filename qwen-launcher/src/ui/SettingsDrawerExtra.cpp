#include "ui/SettingsDrawer.h"

#include <QComboBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QVBoxLayout>

#include "ui/ToggleSwitch.h"

QWidget* SettingsDrawer::buildNotifySection() {
  auto* w = new QWidget(this);
  auto* v = new QVBoxLayout(w);
  v->setContentsMargins(0, 0, 0, 0);
  v->setSpacing(6);
  v->addWidget(makeLabel(QStringLiteral("답변 완료 알림 (발표 안전)")));

  auto* quietRow = new QHBoxLayout();
  quietRow->addWidget(makeLabel(
      QStringLiteral("조용한 알림 (아이콘 배지 + 작업표시줄 깜빡임)")));
  quietRow->addStretch(1);
  m_quiet = new ToggleSwitch(w);
  quietRow->addWidget(m_quiet);
  v->addLayout(quietRow);

  auto* toastRow = new QHBoxLayout();
  toastRow->addWidget(makeLabel(
      QStringLiteral("OS 토스트 팝업도 띄우기 (발표 중엔 끄세요)")));
  toastRow->addStretch(1);
  m_toast = new ToggleSwitch(w);
  toastRow->addWidget(m_toast);
  v->addLayout(toastRow);

  v->addWidget(makeLabel(QStringLiteral(
      "기본은 팝업 없이 창·트레이 아이콘에 완료 점(●)만 표시합니다")));
  return w;
}

QWidget* SettingsDrawer::buildSshSection() {
  auto* w = new QWidget(this);
  auto* v = new QVBoxLayout(w);
  v->setContentsMargins(0, 0, 0, 0);
  v->setSpacing(6);
  v->addWidget(makeLabel(
      QStringLiteral("Linux SSH 실행 설정 (선택 · make 재실행용)")));

  v->addWidget(makeLabel(QStringLiteral("SSH 호스트 (user@host)")));
  m_sshHost = new QLineEdit(w);
  m_sshHost->setObjectName(QStringLiteral("field"));
  m_sshHost->setPlaceholderText(QStringLiteral("sol@10.0.0.5"));
  v->addWidget(m_sshHost);

  v->addWidget(makeLabel(
      QStringLiteral("경로 매핑 (예: Z:\\ -> /home/sol/work/)")));
  m_pathMap = new QLineEdit(w);
  m_pathMap->setObjectName(QStringLiteral("field"));
  m_pathMap->setPlaceholderText(QStringLiteral("Z:\\ -> /home/sol/work/"));
  v->addWidget(m_pathMap);
  return w;
}

QWidget* SettingsDrawer::buildHistorySection() {
  auto* w = new QWidget(this);
  auto* v = new QVBoxLayout(w);
  v->setContentsMargins(0, 0, 0, 0);
  v->setSpacing(6);
  v->addWidget(makeLabel(
      QStringLiteral("대화 기록 (이 PC에 저장 · 개별/전체 삭제)")));

  m_convList = new QComboBox(w);
  m_convList->setObjectName(QStringLiteral("field"));
  v->addWidget(m_convList);

  auto* row = new QHBoxLayout();
  m_convOpen = new QPushButton(QStringLiteral("열기"), w);
  m_convOpen->setObjectName(QStringLiteral("secondaryBtn"));
  m_convDel = new QPushButton(QStringLiteral("삭제"), w);
  m_convDel->setObjectName(QStringLiteral("dangerBtn"));
  row->addWidget(m_convOpen, 1);
  row->addWidget(m_convDel, 1);
  v->addLayout(row);

  m_delAll = new QPushButton(QStringLiteral("전체 대화 삭제"), w);
  m_delAll->setObjectName(QStringLiteral("dangerBtn"));
  v->addWidget(m_delAll);
  connect(m_convOpen, &QPushButton::clicked, this,
          &SettingsDrawer::onConvOpen);
  connect(m_convDel, &QPushButton::clicked, this,
          &SettingsDrawer::onConvDelete);
  connect(m_delAll, &QPushButton::clicked, this,
          &SettingsDrawer::onDeleteAll);
  return w;
}
