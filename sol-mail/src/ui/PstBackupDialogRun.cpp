#include "ui/PstBackupDialog.h"

#include <QCloseEvent>
#include <QCheckBox>
#include <QLabel>
#include <QMetaObject>
#include <QPointer>
#include <QProgressBar>
#include <QPushButton>
#include <QThread>

#include "core/PstBackupService.h"

PstBackupDialog::~PstBackupDialog() {
  if (m_cancelFlag) {
    m_cancelFlag->store(true);
  }
  cleanupThread();
}

void PstBackupDialog::cleanupThread() {
  if (!m_thread) {
    return;
  }
  QThread* th = m_thread;
  m_thread = nullptr;
  th->disconnect(this);
  th->wait();
  delete th;
}

void PstBackupDialog::startBackup() {
  if (m_running) {
    return;
  }
  cleanupThread();
  const QString path = pstPath();
  if (path.isEmpty()) {
    m_error->setText(QStringLiteral(
        "① 저장 경로가 비어 있습니다.\n"
        "② PST 파일을 저장할 위치가 필요합니다.\n"
        "③ 찾아보기…로 쓰기 가능한 .pst 경로를 선택하세요."));
    return;
  }
  pstbackup::Request req;
  req.pstPath = path;
  req.inbox = m_inbox->isChecked();
  req.sent = m_sent->isChecked();
  req.keepMounted = m_keep->isChecked();
  m_error->clear();
  m_status->setText(QStringLiteral("준비 중…"));
  m_bar->setRange(0, 0);  // busy indicator until first progress tick
  m_start->setEnabled(false);
  m_cancel->setEnabled(true);
  m_close->setEnabled(false);
  m_closeWhenDone = false;
  m_running = true;
  m_cancelFlag = std::make_shared<std::atomic_bool>(false);
  auto flag = m_cancelFlag;
  auto factory = m_factory;
  QThread* th = QThread::create([this, req, flag, factory]() {
    std::unique_ptr<pstbackup::PstPort> port;
    if (factory) {
      port = factory();
    } else {
      port = pstbackup::createPort();
    }
    pstbackup::Service svc(std::move(port));
    svc.setCanceled([flag]() { return flag->load(); });
    svc.setProgress([this](const pstbackup::Progress& p) {
      QMetaObject::invokeMethod(
          this, [this, p]() { onProgress(p); }, Qt::QueuedConnection);
    });
    const pstbackup::Report rep = svc.run(req);
    QMetaObject::invokeMethod(
        this, [this, rep]() { onDone(rep); }, Qt::QueuedConnection);
  });
  m_thread = th;
  connect(th, &QThread::finished, this, [this, safe = QPointer<QThread>(th)]() {
    QThread* t = safe.data();
    if (m_thread == t) {
      m_thread = nullptr;
    }
    if (t) {
      t->deleteLater();
    }
  });
  th->start();
}

void PstBackupDialog::onCancelClicked() {
  if (!m_running) {
    return;
  }
  if (m_cancelFlag) {
    m_cancelFlag->store(true);
  }
  m_cancel->setEnabled(false);
  m_status->setText(
      QStringLiteral("취소 중… 현재 메일까지 복사한 뒤 멈춥니다."));
}

void PstBackupDialog::onProgress(const pstbackup::Progress& p) {
  if (!m_running) {
    return;
  }
  m_bar->setRange(0, qMax(1, p.total));
  m_bar->setValue(p.done);
  m_status->setText(p.text());
}

void PstBackupDialog::onDone(const pstbackup::Report& rep) {
  m_last = rep;
  m_running = false;
  m_start->setEnabled(true);
  m_cancel->setEnabled(false);
  m_close->setEnabled(true);
  m_bar->setRange(0, 100);
  m_bar->setValue(rep.ok ? 100 : 0);
  if (rep.ok || rep.canceled) {
    m_error->clear();
    m_status->setText(rep.summary());
  } else {
    m_status->setText(QStringLiteral("백업을 완료하지 못했습니다."));
    m_error->setText(rep.error.text().isEmpty() ? rep.summary()
                                                : rep.error.text());
  }
  emit backupFinished();
  if (m_closeWhenDone) {
    m_closeWhenDone = false;
    reject();
  }
}

void PstBackupDialog::closeEvent(QCloseEvent* e) {
  if (m_running) {
    m_closeWhenDone = true;
    onCancelClicked();
    e->ignore();
    return;
  }
  QDialog::closeEvent(e);
}
