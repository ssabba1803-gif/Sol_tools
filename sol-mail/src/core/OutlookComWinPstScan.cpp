#ifdef _WIN32
#include <windows.h>
#include <ole2.h>

#include "core/OutlookComWinPst.h"
#include "core/OutlookComWinPriv.h"
#include "core/PstTypes.h"

using outlookcom::win::defaultFolder;
using outlookcom::win::invokeV;
using outlookcom::win::itemAt;
using outlookcom::win::oleDateMs;
using outlookcom::win::propCount;
using outlookcom::win::propObj;
using outlookcom::win::propStr;

namespace {
const QString kInboxLabel = QStringLiteral("받은편지함");
const QString kSentLabel = QStringLiteral("보낸편지함");
}  // namespace

pstbackup::Error WinPstPort::scanItems(IDispatch* folder, bool destKeys,
                                       pstbackup::ScanResult* out,
                                       QSet<QString>* keys) {
  IDispatch* items = propObj(folder, L"Items");
  if (!items) {
    return pstbackup::makeIoError(
        QStringLiteral("Outlook 폴더의 메일 목록을 열지 못했습니다."));
  }
  QString storeId;
  IDispatch* store = propObj(folder, L"Store");
  if (store) {
    storeId = propStr(store, L"StoreID");
    store->Release();
  }
  long count = 0;
  if (!propCount(items, &count)) {
    items->Release();
    return pstbackup::makeIoError(
        QStringLiteral("Outlook 폴더의 메일 개수를 확인하지 못했습니다."));
  }
  for (long i = 1; i <= count; ++i) {
    IDispatch* item = itemAt(items, i);
    if (!item) {
      continue;
    }
    const QString msgClass = propStr(item, L"MessageClass");
    if (!msgClass.startsWith(QStringLiteral("IPM.Note"))) {
      item->Release();
      continue;
    }
    const QString entryId = propStr(item, L"EntryID");
    const QString msgId = outlookcom::win::pst::readMessageId(item);
    qint64 received = 0;
    VARIANT dv;
    if (invokeV(item, L"ReceivedTime", DISPATCH_PROPERTYGET, &dv)) {
      received = oleDateMs(dv);
      VariantClear(&dv);
    }
    pstbackup::MailRef m;
    m.entryId = entryId;
    m.sourceStoreId = storeId;
    m.messageId = msgId;
    m.receivedMs = received;
    m.subject = propStr(item, L"Subject");
    m.sizeBytes = outlookcom::win::pst::propLong(item, L"Size");
    item->Release();
    if (entryId.isEmpty()) {
      continue;
    }
    if (destKeys && !msgId.isEmpty()) {
      keys->insert(pstbackup::mailKey(m));
      continue;
    }
    if (destKeys) {
      continue;
    }
    out->totalBytes += m.sizeBytes;
    out->mails.append(m);
  }
  items->Release();
  return pstbackup::Error();
}

pstbackup::Error WinPstPort::scanSource(const QString& scope,
                                        pstbackup::ScanResult* out) {
  if (!m_ns) {
    return pstbackup::makeNotRunningError();
  }
  const bool sent = scope == QStringLiteral("sent");
  IDispatch* folder = defaultFolder(m_ns, sent ? 5 : 6);
  if (!folder) {
    return pstbackup::makeError(
        pstbackup::ErrorCode::IoError,
        QStringLiteral("Outlook 폴더를 열지 못했습니다"),
        QStringLiteral("%1 기본 폴더에 접근하지 못했습니다.")
            .arg(sent ? kSentLabel : kInboxLabel),
        QStringLiteral("Classic Outlook에서 해당 폴더가 있는 계정으로 "
                       "로그인되어 있는지 확인하세요."));
  }
  const pstbackup::Error e = scanItems(folder, false, out, nullptr);
  folder->Release();
  return e;
}

pstbackup::Error WinPstPort::scanExisting(const QString& folderId,
                                          QSet<QString>* keys) {
  IDispatch* folder = m_folders.value(folderId);
  if (!folder) {
    return pstbackup::makeIoError(
        QStringLiteral("PST 대상 폴더가 없습니다."));
  }
  pstbackup::ScanResult ignored;
  return scanItems(folder, true, &ignored, keys);
}

#endif
