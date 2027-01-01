#ifdef _WIN32
#include <windows.h>
#include <ole2.h>

#include <QDir>
#include <QFile>
#include <QMimeDatabase>
#include <QTemporaryDir>

#include "core/OutlookComWinPst.h"
#include "core/OutlookComWinPriv.h"
#include "core/TextUtil.h"

namespace outlookcom {
namespace win {
namespace {

// PR_ATTACH_CONTENT_ID (0x3712001F): set for images embedded in the HTML
// body (signature, business card, inline screenshot). Those are not counted
// as attachments, so the list stops showing them.
QString attachmentContentId(IDispatch* att) {
  IDispatch* pa = propObj(att, L"PropertyAccessor");
  if (!pa) {
    return QString();
  }
  VARIANT arg;
  VariantInit(&arg);
  arg.vt = VT_BSTR;
  arg.bstrVal = SysAllocString(
      L"http://schemas.microsoft.com/mapi/proptag/0x3712001F");
  VARIANT out;
  const outlookcom::win::pst::ComCall r =
      outlookcom::win::pst::invokeNamed(
          pa, L"GetProperty", DISPATCH_METHOD | DISPATCH_PROPERTYGET, &arg, 1,
          &out);
  SysFreeString(arg.bstrVal);
  QString cid;
  if (r.hr == S_OK && out.vt == VT_BSTR && out.bstrVal) {
    cid = QString::fromWCharArray(out.bstrVal, SysStringLen(out.bstrVal));
  }
  VariantClear(&out);
  pa->Release();
  return cid.trimmed();
}

pstbackup::Error readAttachmentsIntoImpl(IDispatch* item,
                                          const QString& tmpDir,
                                          RawMail* mail) {
  IDispatch* atts = propObj(item, L"Attachments");
  if (!atts) {
    return pstbackup::makeIoError(
        QStringLiteral("Outlook 메일의 첨부 목록을 열지 못했습니다."));
  }
  long count = 0;
  if (!propCount(atts, &count)) {
    atts->Release();
    return pstbackup::makeIoError(
        QStringLiteral("Outlook 메일의 첨부 개수를 확인하지 못했습니다."));
  }
  QMimeDatabase mimeDb;
  for (long i = 1; i <= count; ++i) {
    IDispatch* a = itemAt(atts, i);
    if (!a) {
      continue;
    }
    QString name = propStr(a, L"FileName");
    if (name.isEmpty()) {
      name = QStringLiteral("attachment_%1.bin").arg(i);
    } else {
      name = textutil::sanitizeFileName(name);
    }
    const QDir dir(tmpDir);
    const QString rootAbs = QDir::cleanPath(dir.absolutePath());
    const QString path = QDir::cleanPath(
        dir.absoluteFilePath(QStringLiteral("a_%1_%2").arg(i).arg(name)));
    const bool inside = path.startsWith(rootAbs + QLatin1Char('/'));
    if (!inside) {
      a->Release();
      continue;
    }
    VARIANT arg;
    arg.vt = VT_BSTR;
    arg.bstrVal = SysAllocString(
        reinterpret_cast<const wchar_t*>(path.utf16()));
    VARIANT res;
    VariantInit(&res);
    DISPID id = 0;
    OLECHAR* fn = const_cast<OLECHAR*>(L"SaveAsFile");
    if (SUCCEEDED(a->GetIDsOfNames(IID_NULL, &fn, 1, LOCALE_USER_DEFAULT,
                                   &id))) {
      DISPPARAMS dp = {&arg, nullptr, 1, 0};
      a->Invoke(id, IID_NULL, LOCALE_USER_DEFAULT,
                DISPATCH_METHOD | DISPATCH_PROPERTYGET, &dp, &res, nullptr,
                nullptr);
    }
    SysFreeString(arg.bstrVal);
    VariantClear(&res);
    QFile f(path);
    if (f.open(QIODevice::ReadOnly)) {
      RawAttachment ra;
      ra.name = name;
      ra.data = f.readAll();
      ra.mime = mimeDb.mimeTypeForFileNameAndData(name, ra.data).name();
      ra.contentId = attachmentContentId(a);
      ra.inlineDisp = !ra.contentId.isEmpty();
      mail->attachments.append(ra);
    }
    a->Release();
  }
  atts->Release();
  return pstbackup::Error();
}

}  // namespace

pstbackup::Error readAttachments(IDispatch* item, const QString& tmpDir,
                                 RawMail* mail) {
  return readAttachmentsIntoImpl(item, tmpDir, mail);
}

}  // namespace win
}  // namespace outlookcom
#endif
