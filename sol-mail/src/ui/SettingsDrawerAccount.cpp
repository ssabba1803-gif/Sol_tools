#include "ui/SettingsDrawer.h"

#include <QCheckBox>
#include <QComboBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QSpinBox>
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
  m_kind->addItem(QStringLiteral("Exchange · IMAP"),
                  QStringLiteral("imap"));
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

  m_imapBox = new QWidget(page);
  auto* iv = new QVBoxLayout(m_imapBox);
  iv->setContentsMargins(0, 0, 0, 0);
  iv->setSpacing(6);
  iv->addWidget(makeLabel(QStringLiteral("IMAP 서버"), m_imapBox));
  m_imapHost = makeField(m_imapBox, QStringLiteral("mail.company.com"));
  iv->addWidget(m_imapHost);
  auto* pr = new QHBoxLayout();
  pr->setSpacing(6);
  m_imapPort = new QSpinBox(m_imapBox);
  m_imapPort->setObjectName(QStringLiteral("field"));
  m_imapPort->setRange(1, 65535);
  m_imapPort->setValue(993);
  pr->addWidget(m_imapPort, 1);
  m_imapSec = new QComboBox(m_imapBox);
  m_imapSec->setObjectName(QStringLiteral("field"));
  m_imapSec->addItem(QStringLiteral("SSL/TLS"), QStringLiteral("ssl"));
  m_imapSec->addItem(QStringLiteral("STARTTLS"), QStringLiteral("starttls"));
  m_imapSec->addItem(QStringLiteral("없음"), QStringLiteral("none"));
  pr->addWidget(m_imapSec, 2);
  iv->addLayout(pr);
  iv->addWidget(makeLabel(QStringLiteral("계정 (이메일 / AD ID)"), m_imapBox));
  m_imapUser = makeField(m_imapBox, QStringLiteral("user@company.com"));
  iv->addWidget(m_imapUser);
  iv->addWidget(makeLabel(
      QStringLiteral("비밀번호 (암호화 저장, 설정 파일에 남기지 않음)"),
      m_imapBox));
  auto* pwRow = new QHBoxLayout();
  pwRow->setSpacing(6);
  m_pwField = makeField(m_imapBox, QStringLiteral("새 비밀번호"));
  m_pwField->setEchoMode(QLineEdit::Password);
  pwRow->addWidget(m_pwField, 1);
  auto* pwBtn = new QPushButton(QStringLiteral("비밀번호 저장/변경"), m_imapBox);
  pwBtn->setObjectName(QStringLiteral("secondaryBtn"));
  pwBtn->setCursor(Qt::PointingHandCursor);
  pwRow->addWidget(pwBtn);
  iv->addLayout(pwRow);
  iv->addWidget(makeLabel(
      QStringLiteral("비밀번호 마지막 변경일 (YYYY-MM-DD, 선택)"), m_imapBox));
  m_pwChanged = makeField(m_imapBox, QStringLiteral("예: 2026-12-01"));
  iv->addWidget(m_pwChanged);
  m_pwAgeHint = makeHint(QStringLiteral(""), m_imapBox);
  iv->addWidget(m_pwAgeHint);
  v->addWidget(m_imapBox);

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
  v->addStretch(1);
  connect(m_kind, &QComboBox::currentIndexChanged, this,
          &SettingsDrawer::onKindChanged);
  connect(pwBtn, &QPushButton::clicked, this,
          &SettingsDrawer::onSavePassword);
  connect(m_testAccountBtn, &QPushButton::clicked, this,
          &SettingsDrawer::onTestAccount);
  return page;
}
