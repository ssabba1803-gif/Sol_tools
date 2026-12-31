#ifdef _WIN32
#include <windows.h>
#include <ole2.h>

#include "core/OutlookComWinPst.h"
#include "core/OutlookComWinPstRead.h"
#include "core/OutlookComWinPriv.h"
#include "core/PstTypes.h"

using outlookcom::win::propStr;

namespace {

QString comDetail(const outlookcom::win::pst::ComCall& r) {
  if (!r.description.trimmed().isEmpty()) {
    return r.description.trimmed();
  }
  return QStringLiteral("Outlook COM 오류(HRESULT %1)")
      .arg(static_cast<unsigned long>(r.hr), 8, 16, QLatin1Char('0'));
}

pstbackup::Error mailReadError(const pstimport::MailRef& ref,
                               const QString& detail) {
  const QString subject = ref.subject.trimmed().isEmpty()
                              ? QStringLiteral("(제목 없음)")
                              : ref.subject.trimmed();
  return pstbackup::makeError(
      pstbackup::ErrorCode::IoError,
      QStringLiteral("PST 메일을 열지 못했습니다"),
      QStringLiteral("제목 '%1' — %2").arg(subject, detail),
      QStringLiteral("Outlook을 다시 실행한 뒤 같은 .pst를 다시 불러오세요. "
                     "가져오지 못한 메일은 성공으로 기록하지 않아 다음 "
                     "불러오기에서 다시 시도합니다."));
}

void readBody(IDispatch* item, RawMail* out) {
  out->subject = propStr(item, L"Subject");
  out->fromName = propStr(item, L"SenderName");
  out->fromAddr = propStr(item, L"SenderEmailAddress");
  out->bodyHtml = propStr(item, L"HTMLBody");
  out->bodyText = propStr(item, L"Body");
  const QString to = propStr(item, L"To");
  if (!to.isEmpty()) {
    out->to = QStringList{to};
  }
  const QString cc = propStr(item, L"CC");
  if (!cc.isEmpty()) {
    out->cc = QStringList{cc};
  }
}

}  // namespace

pstbackup::Error WinPstReadPort::readMail(const QString& storeId,
                                          const pstimport::MailRef& ref,
                                          RawMail* out) {
  if (!m_ns || !out) {
    return pstbackup::makeNotRunningError();
  }
  const QString sid =
      storeId.trimmed().isEmpty() ? m_storeId : storeId.trimmed();
  if (sid.isEmpty()) {
    return mailReadError(ref,
                         QStringLiteral("PST 저장소 ID가 비어 있습니다"));
  }
  // GetItemFromID(EntryID, StoreID): the StoreID of the mounted PST is the
  // second argument so mails in a store other than the default one open.
  VARIANT args[2];
  VariantInit(&args[0]);
  VariantInit(&args[1]);
  args[0].vt = VT_BSTR;
  args[0].bstrVal = SysAllocString(
      reinterpret_cast<const wchar_t*>(ref.entryId.utf16()));
  args[1].vt = VT_BSTR;
  args[1].bstrVal = SysAllocString(
      reinterpret_cast<const wchar_t*>(sid.utf16()));
  if (!args[0].bstrVal || !args[1].bstrVal) {
    SysFreeString(args[0].bstrVal);
    SysFreeString(args[1].bstrVal);
    return mailReadError(ref,
                         QStringLiteral("조회 인자를 만들지 못했습니다"));
  }
  VARIANT res;
  VariantInit(&res);
  const outlookcom::win::pst::ComCall r = outlookcom::win::pst::invokeNamed(
      m_ns, L"GetItemFromID", DISPATCH_METHOD | DISPATCH_PROPERTYGET, args, 2,
      &res);
  SysFreeString(args[0].bstrVal);
  SysFreeString(args[1].bstrVal);
  if (FAILED(r.hr)) {
    VariantClear(&res);
    return mailReadError(ref, comDetail(r));
  }
  IDispatch* item = outlookcom::win::pst::takeDisp(&res);
  if (!item) {
    return mailReadError(ref, QStringLiteral("메일을 열지 못했습니다"));
  }
  readBody(item, out);
  const pstbackup::Error ae = pstimport::readPstAttachments(item, out);
  item->Release();
  if (!ae.ok()) {
    return ae;
  }
  if (out->subject.trimmed().isEmpty() && out->bodyHtml.isEmpty() &&
      out->bodyText.isEmpty() && out->attachments.isEmpty()) {
    return pstbackup::makeIoError(
        QStringLiteral("PST 메일 내용이 비어 있습니다: %1").arg(ref.subject));
  }
  return pstbackup::Error();
}

#endif
