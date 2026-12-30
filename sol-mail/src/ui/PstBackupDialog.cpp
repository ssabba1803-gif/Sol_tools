#include "ui/PstBackupDialog.h"

#include <QCheckBox>
#include <QFileDialog>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QProgressBar>
#include <QPushButton>
#include <QVBoxLayout>

PstBackupDialog::PstBackupDialog(const QString& defaultPath,
                                 PortFactory factory, QWidget* parent)
    : QDialog(parent), m_factory(std::move(factory)) {
  setWindowTitle(QStringLiteral("PST로 백업"));
  setMinimumWidth(540);
  buildUi();
  setPstPath(defaultPath);
}

QString PstBackupDialog::pstPath() const {
  return m_path ? m_path->text().trimmed() : QString();
}

void PstBackupDialog::setPstPath(const QString& path) {
  if (m_path) {
    m_path->setText(path);
  }
}

void PstBackupDialog::onBrowse() {
  const QString chosen = QFileDialog::getSaveFileName(
      this, QStringLiteral("PST로 백업 저장 위치"), pstPath(),
      QStringLiteral("Outlook 데이터 파일 (*.pst)"));
  if (chosen.isEmpty()) {
    return;
  }
  QString path = chosen;
  if (!path.endsWith(QStringLiteral(".pst"), Qt::CaseInsensitive)) {
    path += QStringLiteral(".pst");
  }
  setPstPath(path);
}

void PstBackupDialog::buildUi() {
  auto* v = new QVBoxLayout(this);
  v->setContentsMargins(16, 14, 16, 14);
  v->setSpacing(8);
  auto* title = new QLabel(QStringLiteral("PST로 백업 (Classic Outlook)"),
                           this);
  title->setObjectName(QStringLiteral("drawerTitle"));
  v->addWidget(title);
  auto* hint = new QLabel(
      QStringLiteral("Classic Outlook의 메일을 유니코드 .pst 파일로 "
                     "복사합니다. 원본 메일은 삭제하지 않으며, 이미 복사된 "
                     "메일은 다시 실행할 때 건너뜁니다."),
      this);
  hint->setObjectName(QStringLiteral("fieldHint"));
  hint->setWordWrap(true);
  v->addWidget(hint);
  v->addWidget(new QLabel(QStringLiteral("저장할 .pst 파일"), this));
  auto* pathRow = new QHBoxLayout();
  pathRow->setSpacing(6);
  m_path = new QLineEdit(this);
  m_path->setObjectName(QStringLiteral("field"));
  m_path->setPlaceholderText(
      QStringLiteral("예: D:\\Backup\\SolMail_Archive_2026.pst"));
  pathRow->addWidget(m_path, 1);
  auto* browse = new QPushButton(QStringLiteral("찾아보기…"), this);
  browse->setObjectName(QStringLiteral("secondaryBtn"));
  browse->setCursor(Qt::PointingHandCursor);
  pathRow->addWidget(browse);
  v->addLayout(pathRow);
  v->addWidget(new QLabel(QStringLiteral("폴더 범위"), this));
  auto* scopeRow = new QHBoxLayout();
  scopeRow->setSpacing(14);
  m_inbox = new QCheckBox(QStringLiteral("받은편지함"), this);
  m_inbox->setChecked(true);
  scopeRow->addWidget(m_inbox);
  m_sent = new QCheckBox(QStringLiteral("보낸편지함"), this);
  m_sent->setChecked(true);
  scopeRow->addWidget(m_sent);
  scopeRow->addStretch(1);
  v->addLayout(scopeRow);
  m_keep = new QCheckBox(
      QStringLiteral("백업 후 Outlook에 PST 연결 유지 (해제하면 분리)"), this);
  m_keep->setChecked(true);
  v->addWidget(m_keep);
  m_bar = new QProgressBar(this);
  m_bar->setRange(0, 100);
  m_bar->setValue(0);
  v->addWidget(m_bar);
  m_status = new QLabel(QStringLiteral("대기 중"), this);
  m_status->setObjectName(QStringLiteral("statusMsg"));
  m_status->setWordWrap(true);
  v->addWidget(m_status);
  m_error = new QLabel(QString(), this);
  m_error->setWordWrap(true);
  m_error->setStyleSheet(QStringLiteral("color:#F87171;"));
  v->addWidget(m_error);
  auto* btnRow = new QHBoxLayout();
  btnRow->setSpacing(6);
  m_start = new QPushButton(QStringLiteral("PST로 백업 시작"), this);
  m_start->setObjectName(QStringLiteral("primaryBtn"));
  m_start->setCursor(Qt::PointingHandCursor);
  btnRow->addWidget(m_start);
  m_cancel = new QPushButton(QStringLiteral("취소"), this);
  m_cancel->setObjectName(QStringLiteral("secondaryBtn"));
  m_cancel->setCursor(Qt::PointingHandCursor);
  m_cancel->setEnabled(false);
  btnRow->addWidget(m_cancel);
  btnRow->addStretch(1);
  m_close = new QPushButton(QStringLiteral("닫기"), this);
  m_close->setObjectName(QStringLiteral("secondaryBtn"));
  m_close->setCursor(Qt::PointingHandCursor);
  btnRow->addWidget(m_close);
  v->addLayout(btnRow);
  connect(browse, &QPushButton::clicked, this, &PstBackupDialog::onBrowse);
  connect(m_start, &QPushButton::clicked, this,
          &PstBackupDialog::startBackup);
  connect(m_cancel, &QPushButton::clicked, this,
          &PstBackupDialog::onCancelClicked);
  connect(m_close, &QPushButton::clicked, this, &QDialog::reject);
}
