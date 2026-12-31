#pragma once

#ifdef _WIN32
#include <windows.h>
#include <ole2.h>

#include <QHash>
#include <QString>

#include "core/PstImportPort.h"

// Windows Classic Outlook COM implementation of the read side used by
// "PST 불러오기". The .pst handed to it is always a temporary copy.
class WinPstReadPort : public pstimport::PstReadPort {
 public:
  WinPstReadPort() = default;
  ~WinPstReadPort() override;
  bool supported() const override;
  pstbackup::Error ensureReady() override;
  pstbackup::Error openStore(const QString& pstPath,
                             QString* storeId) override;
  pstbackup::Error listFolders(const QString& storeId,
                               QVector<pstimport::FolderInfo>* out,
                               bool* truncated) override;
  pstbackup::Error readMails(const QString& storeId, const QString& folderPath,
                             QVector<pstimport::MailRef>* out) override;
  pstbackup::Error readMail(const QString& storeId,
                            const pstimport::MailRef& ref,
                            RawMail* out) override;
  void closeStore(const QString& storeId) override;

 private:
  void releaseAll();
  pstbackup::Error collectFolders(IDispatch* folder, const QString& path);
  pstbackup::Error addStore(const QString& pstPath);

  IDispatch* m_app = nullptr;
  IDispatch* m_ns = nullptr;
  QString m_storeId;
  QHash<QString, IDispatch*> m_folders;  // display path -> folder
  QVector<pstimport::FolderInfo> m_folderOrder;
  bool m_comInit = false;
  bool m_truncated = false;
};

namespace pstimport {

// Saves every attachment of a PST mail into mail->attachments. Any failure
// (temp folder, SaveAsFile, reading the temp file) is returned so the caller
// does not record an incomplete mail as imported.
pstbackup::Error readPstAttachments(IDispatch* item, RawMail* mail);

}  // namespace pstimport

#endif
