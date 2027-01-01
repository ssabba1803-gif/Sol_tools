#pragma once

#ifdef _WIN32
#include <windows.h>
#include <ole2.h>

#include <QHash>
#include <QSet>
#include <QString>

#include "core/PstPort.h"

namespace outlookcom {
namespace win {
namespace pst {

struct ComCall {
  HRESULT hr = E_FAIL;
  QString description;
};

// args are in natural order (arg0 first); Invoke receives them reversed.
ComCall invokeNamed(IDispatch* obj, const wchar_t* name, WORD flags,
                    VARIANT* args, int argc, VARIANT* out);
ComCall invokeNone(IDispatch* obj, const wchar_t* name, WORD flags,
                   VARIANT* out);
IDispatch* takeDisp(VARIANT* v);
long propLong(IDispatch* o, const wchar_t* n);
QString readMessageId(IDispatch* item);
pstbackup::Error mapComFailure(HRESULT hr, const QString& desc,
                               bool addStore);
pstbackup::Error addStoreEx(IDispatch* ns, const QString& pstPath);

}  // namespace pst
}  // namespace win
}  // namespace outlookcom

// Windows Classic Outlook COM port used by pstbackup::Service.
class WinPstPort : public pstbackup::PstPort {
 public:
  WinPstPort() = default;
  ~WinPstPort() override;
  bool supported() const override;
  pstbackup::Error ensureReady() override;
  pstbackup::Error openStore(const QString& pstPath,
                             QString* storeId) override;
  bool storeWasCreated() const override { return m_createdStore; }
  pstbackup::Error ensureFolder(const QString& storeId, const QString& name,
                                QString* folderId) override;
  pstbackup::Error scanSource(const QString& scope,
                              pstbackup::ScanResult* out) override;
  pstbackup::Error scanExisting(const QString& folderId,
                                QSet<QString>* keys) override;
  pstbackup::Error copyMail(const pstbackup::MailRef& mail,
                            const QString& folderId) override;
  void closeStore(const QString& storeId, bool keepMounted) override;

 private:
  void releaseAll();
  IDispatch* findStoreRoot(const QString& pstPath) const;
  IDispatch* findSubfolder(IDispatch* root, const QString& name) const;
  IDispatch* ensureSubfolder(IDispatch* root, const QString& name,
                             pstbackup::Error* err);
  pstbackup::Error scanItems(IDispatch* folder, bool destKeys,
                             pstbackup::ScanResult* out,
                             QSet<QString>* keys);

  IDispatch* m_app = nullptr;
  IDispatch* m_ns = nullptr;
  QHash<QString, IDispatch*> m_folders;
  bool m_comInit = false;
  bool m_createdStore = false;
};

#endif
