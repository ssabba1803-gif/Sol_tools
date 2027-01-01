#include "ui/NaverImapPanel.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QSpinBox>
#include <QVBoxLayout>

namespace {

QLabel* makeLabel(const QString& text, QWidget* parent) {
  auto* l = new QLabel(text, parent);
  l->setObjectName(QStringLiteral("fieldLabel"));
  return l;
}

QLabel* makeHint(const QString& text, QWidget* parent) {
  auto* l = new QLabel(text, parent);
  l->setObjectName(QStringLiteral("fieldHint"));
  l->setWordWrap(true);
  return l;
}

QPushButton* makeButton(const QString& text, QWidget* parent) {
  auto* b = new QPushButton(text, parent);
  b->setObjectName(QStringLiteral("secondaryBtn"));
  b->setCursor(Qt::PointingHandCursor);
  return b;
}

QLineEdit* makeEdit(QWidget* parent, const QString& placeholder) {
  auto* e = new QLineEdit(parent);
  e->setObjectName(QStringLiteral("field"));
  e->setPlaceholderText(placeholder);
  return e;
}

}  // namespace

NaverImapPanel::NaverImapPanel(QWidget* parent) : QWidget(parent) {
  auto* v = new QVBoxLayout(this);
  v->setContentsMargins(0, 0, 0, 0);
  v->setSpacing(6);
  v->addWidget(makeLabel(QStringLiteral("네이버 아이디(이메일)"), this));
  m_account = makeEdit(this, QStringLiteral("id@naver.com"));
  v->addWidget(m_account);
  v->addWidget(makeLabel(QStringLiteral("앱 비밀번호"), this));
  m_password = makeEdit(this, QStringLiteral("네이버 앱 비밀번호"));
  m_password->setEchoMode(QLineEdit::Password);
  v->addWidget(m_password);
  m_server = makeHint(QString(), this);
  v->addWidget(m_server);
  auto* countRow = new QHBoxLayout();
  countRow->addWidget(makeLabel(QStringLiteral("최근 동기화 건수"), this));
  countRow->addStretch(1);
  m_recent = new QSpinBox(this);
  m_recent->setObjectName(QStringLiteral("field"));
  m_recent->setRange(1, 2000);
  m_recent->setValue(100);
  m_recent->setSuffix(QStringLiteral("통"));
  countRow->addWidget(m_recent);
  v->addLayout(countRow);
  auto* row1 = new QHBoxLayout();
  row1->setSpacing(6);
  m_testBtn = makeButton(QStringLiteral("연결 테스트"), this);
  m_syncBtn = makeButton(QStringLiteral("동기화"), this);
  m_disconnectBtn = makeButton(QStringLiteral("연결 해제"), this);
  row1->addWidget(m_testBtn);
  row1->addWidget(m_syncBtn);
  row1->addWidget(m_disconnectBtn);
  v->addLayout(row1);
  auto* row2 = new QHBoxLayout();
  row2->setSpacing(6);
  m_backupBtn = makeButton(QStringLiteral("백업(EML 내보내기)"), this);
  m_restoreBtn =
      makeButton(QStringLiteral("백업을 받은메일함으로 복원"), this);
  row2->addWidget(m_backupBtn);
  row2->addWidget(m_restoreBtn);
  v->addLayout(row2);
  m_hint = makeHint(
      QStringLiteral("네이버 메일 환경설정 → POP3/IMAP 설정에서 IMAP 켜기 · "
                     "2단계 인증 시 앱 비밀번호 발급"),
      this);
  v->addWidget(m_hint);
  connect(m_testBtn, &QPushButton::clicked, this,
          &NaverImapPanel::testRequested);
  connect(m_syncBtn, &QPushButton::clicked, this,
          &NaverImapPanel::syncRequested);
  connect(m_disconnectBtn, &QPushButton::clicked, this,
          &NaverImapPanel::disconnectRequested);
  connect(m_backupBtn, &QPushButton::clicked, this,
          &NaverImapPanel::backupRequested);
  connect(m_restoreBtn, &QPushButton::clicked, this,
          &NaverImapPanel::restoreRequested);
}

void NaverImapPanel::load(const AppSettings& s) {
  m_account->setText(s.naverImapAccount);
  m_password->setText(s.naverImapPassword);
  m_recent->setValue(qBound(1, s.naverImapRecent, 2000));
  m_host = s.naverImapHost.trimmed().isEmpty()
               ? QStringLiteral("imap.naver.com")
               : s.naverImapHost.trimmed();
  const bool portOk = s.naverImapPort >= 1 && s.naverImapPort <= 65535;
  m_port = portOk ? s.naverImapPort : 993;
  m_server->setText(QStringLiteral("서버 %1 : %2 · SSL/TLS (인증서 검증 · "
                                   "읽기 전용 동기화)")
                        .arg(m_host)
                        .arg(m_port));
}

void NaverImapPanel::collect(AppSettings* a) const {
  a->naverImapHost = m_host;
  a->naverImapPort = m_port;
  a->naverImapAccount = m_account->text().trimmed();
  a->naverImapPassword = m_password->text().trimmed();
  a->naverImapRecent = m_recent->value();
}

void NaverImapPanel::clearPassword() {
  m_password->clear();
}

void NaverImapPanel::setBusy(bool busy) {
  const bool on = !busy;
  QPushButton* buttons[] = {m_testBtn, m_syncBtn, m_disconnectBtn,
                            m_backupBtn, m_restoreBtn};
  for (QPushButton* b : buttons) {
    b->setEnabled(on);
  }
}
