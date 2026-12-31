#include <QCloseEvent>
#include <QLabel>
#include <QProgressBar>
#include <QPushButton>

#include "ui/PstImportDialog.h"

void PstImportDialog::onProgress(const pstimport::Progress& p) {
  if (!m_running) {
    return;
  }
  if (p.foldersTotal > 0) {
    m_bar->setRange(0, qMax(1, p.foldersTotal));
    m_bar->setValue(p.foldersDone);
  } else {
    m_bar->setRange(0, 0);
  }
  m_status->setText(p.text());
}

void PstImportDialog::onDone(const pstimport::Report& rep) {
  m_last = rep;
  m_running = false;
  m_start->setEnabled(true);
  m_cancel->setEnabled(false);
  m_close->setEnabled(true);
  m_bar->setRange(0, 100);
  m_bar->setValue(rep.ok ? 100 : 0);
  if (rep.ok || rep.canceled) {
    m_status->setText(rep.summary());
    m_error->setText(rep.ok ? rep.warning() : QString());
  } else {
    m_status->setText(QStringLiteral("PST 불러오기를 완료하지 못했습니다."));
    m_error->setText(rep.error.text().isEmpty() ? rep.summary()
                                                : rep.error.text());
  }
  emit importFinished(rep.imported);
  if (m_closeWhenDone) {
    m_closeWhenDone = false;
    reject();
  }
}

void PstImportDialog::closeEvent(QCloseEvent* e) {
  if (m_running) {
    m_closeWhenDone = true;
    onCancelClicked();
    e->ignore();
    return;
  }
  QDialog::closeEvent(e);
}
