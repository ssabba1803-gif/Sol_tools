#include "ui/PstImportDialog.h"

#include <QCloseEvent>
#include <QDir>
#include <QLabel>
#include <QMetaObject>
#include <QPointer>
#include <QProgressBar>
#include <QPushButton>
#include <QThread>

#include "core/AppPaths.h"
#include "core/AttachmentStore.h"
#include "core/MailDatabase.h"

PstImportDialog::~PstImportDialog() {
  if (m_cancelFlag) {
    m_cancelFlag->store(true);
  }
  cleanupThread();
}

void PstImportDialog::cleanupThread() {
  if (!m_thread) {
    return;
  }
  QThread* th = m_thread;
  m_thread = nullptr;
  th->disconnect(this);
  th->wait();
  delete th;
}

void PstImportDialog::startImport() {
  if (m_running) {
    return;
  }
  cleanupThread();
  pstimport::Request req;
  req.pstPath = pstPath();
  QString resolved;
  const pstbackup::Error ve = pstimport::validateRequest(req, &resolved);
  if (!ve.ok()) {
    m_error->setText(ve.text());
    return;
  }
  m_error->clear();
  m_status->setText(QStringLiteral("원본 .pst 복사본을 만드는 중…"));
  m_bar->setRange(0, 0);
  m_start->setEnabled(false);
  m_cancel->setEnabled(true);
  m_close->setEnabled(false);
  m_closeWhenDone = false;
  m_running = true;
  m_cancelFlag = std::make_shared<std::atomic_bool>(false);
  auto flag = m_cancelFlag;
  auto factory = m_factory;
  const QString dataDir = m_dataDir;
  const QString dbPath =
      QDir(m_dataDir).filePath(QStringLiteral("sol-mail.db"));
  QThread* th = QThread::create([this, req, flag, factory, dataDir, dbPath]() {
    MailDatabase db;
    QString err;
    pstimport::Report rep;
    if (!db.open(dbPath, &err)) {
      rep.error = pstbackup::makeIoError(
          QStringLiteral("로컬 DB를 열지 못했습니다: %1").arg(err));
    } else {
      AttachmentStore store(
          QDir(dataDir).filePath(QStringLiteral("attachments")));
      std::unique_ptr<pstimport::PstReadPort> port =
          factory ? factory() : pstimport::createReadPort();
      std::shared_ptr<pstimport::PstReadPort> shared(port.release());
      pstimport::Service svc(db, store, shared);
      svc.setCanceled([flag]() { return flag->load(); });
      svc.setProgress([this](const pstimport::Progress& p) {
        QMetaObject::invokeMethod(
            this, [this, p]() { onProgress(p); }, Qt::QueuedConnection);
      });
      rep = svc.run(req);
      db.close();
    }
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

void PstImportDialog::onCancelClicked() {
  if (!m_running) {
    return;
  }
  if (m_cancelFlag) {
    m_cancelFlag->store(true);
  }
  m_cancel->setEnabled(false);
  m_status->setText(
      QStringLiteral("취소 중… 현재 폴더까지 가져온 뒤 멈춥니다."));
}
