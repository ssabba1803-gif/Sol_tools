#include "ui/PstImportDialog.h"

#include <QFileDialog>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QProgressBar>
#include <QPushButton>
#include <QVBoxLayout>

PstImportDialog::PstImportDialog(const QString& dataDir, PortFactory factory,
                                 QWidget* parent)
    : QDialog(parent), m_dataDir(dataDir), m_factory(std::move(factory)) {
  setWindowTitle(QStringLiteral("PST 불러오기"));
  setMinimumWidth(560);
  buildUi();
}

QString PstImportDialog::pstPath() const {
  return m_path ? m_path->text().trimmed() : QString();
}

void PstImportDialog::setPstPath(const QString& path) {
  if (m_path) {
    m_path->setText(path);
  }
}

void PstImportDialog::onBrowse() {
  const QString chosen = QFileDialog::getOpenFileName(
      this, QStringLiteral("불러올 .pst 파일 선택"), pstPath(),
      QStringLiteral("Outlook 데이터 파일 (*.pst)"));
  if (chosen.isEmpty()) {
    return;
  }
  setPstPath(chosen);
}

void PstImportDialog::buildUi() {
  auto* v = new QVBoxLayout(this);
  v->setContentsMargins(16, 14, 16, 14);
  v->setSpacing(8);
  auto* title = new QLabel(QStringLiteral("PST 불러오기 (Classic Outlook)"),
                           this);
  title->setObjectName(QStringLiteral("drawerTitle"));
  v->addWidget(title);
  auto* hint = new QLabel(
      QStringLiteral("기존 .pst 파일의 메일을 Sol Mail 로컬 DB로 "
                     "가져옵니다. 원본 파일은 읽기만 하며(임시 복사본 사용) "
                     "전혀 바뀌지 않고, 이미 가져온 메일은 건너뜁니다."),
      this);
  hint->setObjectName(QStringLiteral("fieldHint"));
  hint->setWordWrap(true);
  v->addWidget(hint);
  v->addWidget(new QLabel(QStringLiteral("불러올 .pst 파일"), this));
  auto* row = new QHBoxLayout();
  row->setSpacing(6);
  m_path = new QLineEdit(this);
  m_path->setObjectName(QStringLiteral("field"));
  m_path->setPlaceholderText(
      QStringLiteral("예: D:\\Backup\\Outlook_2024.pst"));
  row->addWidget(m_path, 1);
  auto* browse = new QPushButton(QStringLiteral("찾아보기…"), this);
  browse->setObjectName(QStringLiteral("secondaryBtn"));
  browse->setCursor(Qt::PointingHandCursor);
  row->addWidget(browse);
  v->addLayout(row);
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
  m_start = new QPushButton(QStringLiteral("불러오기 시작"), this);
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
  connect(browse, &QPushButton::clicked, this, &PstImportDialog::onBrowse);
  connect(m_start, &QPushButton::clicked, this,
          &PstImportDialog::startImport);
  connect(m_cancel, &QPushButton::clicked, this,
          &PstImportDialog::onCancelClicked);
  connect(m_close, &QPushButton::clicked, this, &QDialog::reject);
}
