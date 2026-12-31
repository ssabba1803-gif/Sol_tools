#include "ui/SettingsDrawer.h"

#include <QCheckBox>
#include <QComboBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QVBoxLayout>

QWidget* SettingsDrawer::buildAccountPage() {
  auto* page = new QWidget();
  page->setObjectName(QStringLiteral("drawerPage"));
  auto* v = new QVBoxLayout(page);
  v->setContentsMargins(16, 10, 16, 12);
  v->setSpacing(8);
  v->addWidget(makeLabel(QStringLiteral("메일 계정 유형"), page));
  m_kind = new QComboBox(page);
  m_kind->setObjectName(QStringLiteral("field"));
  m_kind->addItem(QStringLiteral("Classic Outlook COM"),
                  QStringLiteral("com"));
  m_kind->addItem(QStringLiteral(".eml 폴더"), QStringLiteral("eml"));
  v->addWidget(m_kind);
  m_kindHint = makeHint(QStringLiteral(""), page);
  v->addWidget(m_kindHint);

  m_emlBox = new QWidget(page);
  auto* ev = new QVBoxLayout(m_emlBox);
  ev->setContentsMargins(0, 0, 0, 0);
  ev->setSpacing(6);
  ev->addWidget(makeLabel(QStringLiteral("EML 폴더"), m_emlBox));
  m_emlFolder = makeField(m_emlBox, QStringLiteral("C:\\Mail\\eml"));
  ev->addWidget(m_emlFolder);
  v->addWidget(m_emlBox);

  auto* div = new QFrame(page);
  div->setFixedHeight(1);
  div->setStyleSheet(QStringLiteral("background:#26262E;"));
  v->addWidget(div);
  v->addWidget(makeLabel(QStringLiteral("동기화 폴더"), page));
  auto* chkRow = new QHBoxLayout();
  chkRow->setSpacing(14);
  m_syncInbox = new QCheckBox(QStringLiteral("받은편지함"), page);
  m_syncInbox->setChecked(true);
  chkRow->addWidget(m_syncInbox);
  m_syncSent = new QCheckBox(QStringLiteral("보낸편지함"), page);
  m_syncSent->setChecked(true);
  chkRow->addWidget(m_syncSent);
  chkRow->addStretch(1);
  v->addLayout(chkRow);
  m_syncFolders =
      makeField(page, QStringLiteral("추가 폴더 (쉼표로 구분, 예: Projects)"));
  v->addWidget(m_syncFolders);
  v->addWidget(makeHint(
      QStringLiteral("받은편지함 · 보낸편지함이 기본 포함됩니다."), page));
  m_testAccountBtn =
      new QPushButton(QStringLiteral("계정 연결 테스트"), page);
  m_testAccountBtn->setObjectName(QStringLiteral("secondaryBtn"));
  m_testAccountBtn->setCursor(Qt::PointingHandCursor);
  v->addWidget(m_testAccountBtn);
  m_accountStatus = new QLabel(QStringLiteral(""), page);
  m_accountStatus->setObjectName(QStringLiteral("statusMsg"));
  m_accountStatus->setWordWrap(true);
  v->addWidget(m_accountStatus);
  v->addWidget(makeHint(
      QStringLiteral("연결 OK가 나오면 설정이 자동 저장되고 Outlook 메일을 "
                     "바로 가져옵니다. 기존 .pst 파일의 메일은 "
                     "`백업 · 정리 → PST 불러오기`로 가져올 수 있습니다."),
      page));
  v->addStretch(1);
  connect(m_kind, &QComboBox::currentIndexChanged, this,
          &SettingsDrawer::onKindChanged);
  connect(m_testAccountBtn, &QPushButton::clicked, this,
          &SettingsDrawer::onTestAccount);
  return page;
}
