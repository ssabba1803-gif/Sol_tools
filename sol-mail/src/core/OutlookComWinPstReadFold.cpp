#ifdef _WIN32
#include <windows.h>
#include <ole2.h>

#include "core/OutlookComWinPst.h"
#include "core/OutlookComWinPstRead.h"
#include "core/OutlookComWinPriv.h"
#include "core/PstTypes.h"

using outlookcom::win::invokeV;
using outlookcom::win::itemAt;
using outlookcom::win::oleDateMs;
using outlookcom::win::propCount;
using outlookcom::win::propObj;
using outlookcom::win::propStr;

void WinPstReadPort::collectFolders(IDispatch* folder, const QString& path) {
  if (!folder) {
    return;
  }
  if (m_folders.size() >= pstimport::kMaxPstFolders) {
    m_truncated = true;
    return;
  }
  IDispatch* items = propObj(folder, L"Items");
  const long count = items ? propCount(items) : 0;
  if (items) {
    items->Release();
  }
  m_folders.insert(path, folder);
  folder->AddRef();
  pstimport::FolderInfo info;
  info.path = path;
  info.mailCount = int(count);
  m_folderOrder.append(info);
  IDispatch* subs = propObj(folder, L"Folders");
  if (!subs) {
    return;
  }
  const long subCount = propCount(subs);
  for (long i = 1; i <= subCount; ++i) {
    IDispatch* sub = itemAt(subs, i);
    if (!sub) {
      continue;
    }
    const QString name = propStr(sub, L"Name");
    if (name.trimmed().isEmpty()) {
      sub->Release();
      continue;
    }
    const QString child =
        path.isEmpty() ? name : path + QLatin1Char('/') + name;
    collectFolders(sub, child);
    sub->Release();
  }
  subs->Release();
}

pstbackup::Error WinPstReadPort::listFolders(
    const QString& storeId, QVector<pstimport::FolderInfo>* out,
    bool* truncated) {
  Q_UNUSED(storeId);
  if (truncated) {
    *truncated = false;
  }
  IDispatch* root = m_folders.value(QString());
  if (!root) {
    return pstbackup::makeIoError(
        QStringLiteral("PST 저장소가 열려 있지 않습니다."));
  }
  m_folderOrder.clear();
  m_truncated = false;
  collectFolders(root, QString());
  if (truncated) {
    *truncated = m_truncated;
  }
  // The store root itself has no display name; drop it from the listing.
  for (const pstimport::FolderInfo& info : m_folderOrder) {
    if (!info.path.isEmpty() && info.mailCount > 0) {
      out->append(info);
    }
  }
  return pstbackup::Error();
}

pstbackup::Error WinPstReadPort::readMails(
    const QString& storeId, const QString& folderPath,
    QVector<pstimport::MailRef>* out) {
  Q_UNUSED(storeId);
  IDispatch* folder = m_folders.value(folderPath);
  if (!folder) {
    return pstbackup::makeIoError(
        QStringLiteral("PST 폴더를 찾지 못했습니다: %1").arg(folderPath));
  }
  IDispatch* items = propObj(folder, L"Items");
  if (!items) {
    return pstbackup::makeIoError(
        QStringLiteral("PST 폴더의 메일 목록을 열지 못했습니다."));
  }
  const long count = propCount(items);
  for (long i = 1; i <= count; ++i) {
    IDispatch* item = itemAt(items, i);
    if (!item) {
      continue;
    }
    const QString msgClass = propStr(item, L"MessageClass");
    const QString entryId = propStr(item, L"EntryID");
    const bool note = msgClass.startsWith(QStringLiteral("IPM.Note")) &&
                      !entryId.isEmpty();
    if (!note) {
      item->Release();
      continue;
    }
    pstimport::MailRef ref;
    ref.entryId = entryId;
    ref.subject = propStr(item, L"Subject");
    ref.sizeBytes = outlookcom::win::pst::propLong(item, L"Size");
    VARIANT dv;
    if (invokeV(item, L"ReceivedTime", DISPATCH_PROPERTYGET, &dv)) {
      ref.receivedMs = oleDateMs(dv);
      VariantClear(&dv);
    }
    item->Release();
    out->append(ref);
  }
  items->Release();
  return pstbackup::Error();
}

#endif
