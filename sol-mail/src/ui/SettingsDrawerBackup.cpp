#include "ui/SettingsDrawer.h"

#include <QComboBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QTimeEdit>
#include <QVBoxLayout>

#include "core/PstImportPort.h"
#include "core/PstPort.h"
#include "ui/ToggleSwitch.h"

QWidget* SettingsDrawer::buildBackupPage() {
  auto* page = new QWidget();
  page->setObjectName(QStringLiteral("drawerPage"));
  auto* v = new QVBoxLayout(page);
  v->setContentsMargins(16, 10, 16, 12);
  v->setSpacing(8);
  v->addWidget(makeLabel(QStringLiteral("백업 폴더"), page));
  m_backupDir = makeField(page, QStringLiteral("비우면 기본 백업 폴더"));
  v->addWidget(m_backupDir);
  v->addWidget(makeLabel(QStringLiteral("자동 백업 주기 · 시각"), page));
  auto* row1 = new QHBoxLayout();
  row1->setSpacing(6);
  m_period = new QComboBox(page);
  m_period->setObjectName(QStringLiteral("field"));
  m_period->addItem(QStringLiteral("매일"), QStringLiteral("daily"));
  m_period->addItem(QStringLiteral("평일"), QStringLiteral("weekdays"));
  m_period->addItem(QStringLiteral("매주 월요일"), QStringLiteral("weekly"));
  row1->addWidget(m_period, 2);
  m_backupTime = new QTimeEdit(page);
  m_backupTime->setObjectName(QStringLiteral("field"));
  m_backupTime->setDisplayFormat(QStringLiteral("HH:mm"));
  m_backupTime->setTime(QTime(0, 0));
  row1->addWidget(m_backupTime, 1);
  v->addLayout(row1);
  v->addWidget(makeHint(
      QStringLiteral("자정에 PC가 꺼져 있으면 켜져 있는 다음 실행 때 밀린 "
                     "메일을 한 번에 증분 백업합니다."),
      page));
  v->addWidget(makeLabel(QStringLiteral("월요 정리 스캔 시각"), page));
  m_scanTime = new QTimeEdit(page);
  m_scanTime->setObjectName(QStringLiteral("field"));
  m_scanTime->setDisplayFormat(QStringLiteral("HH:mm"));
  m_scanTime->setTime(QTime(6, 0));
  v->addWidget(m_scanTime);
  auto* btnRow = new QHBoxLayout();
  btnRow->setSpacing(6);
  m_backupBtn = new QPushButton(QStringLiteral("지금 백업"), page);
  m_backupBtn->setObjectName(QStringLiteral("secondaryBtn"));
  m_backupBtn->setCursor(Qt::PointingHandCursor);
  btnRow->addWidget(m_backupBtn);
  m_scanBtn = new QPushButton(QStringLiteral("정리 스캔"), page);
  m_scanBtn->setObjectName(QStringLiteral("secondaryBtn"));
  m_scanBtn->setCursor(Qt::PointingHandCursor);
  btnRow->addWidget(m_scanBtn);
  m_schedBtn =
      new QPushButton(QStringLiteral("작업 스케줄러 등록"), page);
  m_schedBtn->setObjectName(QStringLiteral("secondaryBtn"));
  m_schedBtn->setCursor(Qt::PointingHandCursor);
  btnRow->addWidget(m_schedBtn);
  v->addLayout(btnRow);
  auto* div = new QFrame(page);
  div->setFixedHeight(1);
  div->setStyleSheet(QStringLiteral("background:#26262E;"));
  v->addWidget(div);
  m_pstImportBtn = new QPushButton(QStringLiteral("PST 불러오기…"), page);
  m_pstImportBtn->setObjectName(QStringLiteral("primaryBtn"));
  m_pstImportBtn->setCursor(Qt::PointingHandCursor);
  m_pstImportBtn->setEnabled(pstimport::pstImportSupported());
  v->addWidget(m_pstImportBtn);
  m_pstImportHint = makeHint(QStringLiteral(""), page);
  m_pstImportHint->setText(
      pstimport::pstImportSupported()
          ? QStringLiteral("기존 .pst 파일의 메일을 로컬 DB로 가져옵니다. 원본 "
                           "파일은 그대로이며(임시 복사본만 읽음) 이미 가져온 "
                           "메일은 건너뜁니다. 사이드바 `PST 편지함`에 "
                           "표시됩니다.")
          : QStringLiteral("Classic Outlook(Windows) 전용 기능 — 이 환경에서는 "
                           "사용할 수 없습니다."));
  v->addWidget(m_pstImportHint);
  m_pstBtn = new QPushButton(QStringLiteral("PST로 백업…"), page);
  m_pstBtn->setObjectName(QStringLiteral("secondaryBtn"));
  m_pstBtn->setCursor(Qt::PointingHandCursor);
  m_pstAvailable = pstbackup::pstSupported();
  m_pstBtn->setEnabled(m_pstAvailable);
  v->addWidget(m_pstBtn);
  m_pstHint = makeHint(QStringLiteral(""), page);
  if (m_pstAvailable) {
    m_pstHint->setText(QStringLiteral(
        "Classic Outlook의 메일을 유니코드 .pst 파일로 복사합니다. "
        "원본은 삭제하지 않습니다."));
  } else {
    m_pstHint->setText(QStringLiteral(
        "Classic Outlook(Windows) 전용 기능 — 이 환경에서는 사용할 수 "
        "없습니다."));
  }
  v->addWidget(m_pstHint);
  auto* div2 = new QFrame(page);
  div2->setFixedHeight(1);
  div2->setStyleSheet(QStringLiteral("background:#26262E;"));
  v->addWidget(div2);
  auto* toastRow = new QHBoxLayout();
  toastRow->setSpacing(10);
  m_toast = new ToggleSwitch(page);
  toastRow->addWidget(m_toast);
  toastRow->addWidget(
      makeLabel(QStringLiteral("중요 메일 OS 토스트 팝업 (기본 OFF)"), page));
  toastRow->addStretch(1);
  v->addLayout(toastRow);
  v->addWidget(makeHint(
      QStringLiteral("🔴 지금 볼 것 도착 시 창 배지 ● + 작업표시줄 깜빡임. "
                     "메일을 읽거나 창을 열면 배지가 꺼집니다."),
      page));
  m_backupStatus = new QLabel(QStringLiteral(""), page);
  m_backupStatus->setObjectName(QStringLiteral("statusMsg"));
  m_backupStatus->setWordWrap(true);
  v->addWidget(m_backupStatus);
  v->addStretch(1);
  connect(m_backupBtn, &QPushButton::clicked, this,
          &SettingsDrawer::backupNowRequested);
  connect(m_scanBtn, &QPushButton::clicked, this,
          &SettingsDrawer::cleanupScanRequested);
  connect(m_schedBtn, &QPushButton::clicked, this,
          &SettingsDrawer::installScheduleRequested);
  connect(m_pstBtn, &QPushButton::clicked, this,
          &SettingsDrawer::pstBackupRequested);
  connect(m_pstImportBtn, &QPushButton::clicked, this,
          &SettingsDrawer::pstImportRequested);
  return page;
}
