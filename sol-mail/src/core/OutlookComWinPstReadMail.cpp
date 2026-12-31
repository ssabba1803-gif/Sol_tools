#ifdef _WIN32
#include <windows.h>
#include <ole2.h>

#include <QDir>
#include <QFile>
#include <QMimeDatabase>
#include <QTemporaryDir>

#include "core/OutlookComWinPst.h"
#include "core/OutlookComWinPstRead.h"
#include "core/OutlookComWinPriv.h"
#include "core/PstTypes.h"
#include "core/TextUtil.h"

using outlookcom::win::invokeV;
using outlookcom::win::itemAt;
using outlookcom::win::propCount;
using outlookcom::win::propObj;
using outlookcom::win::propStr;

namespace {

void readAttachments(IDispatch* item, const QString& tmpDir, RawMail* mail) {
  IDispatch* atts = propObj(item, L"Attachments");
  if (!atts) {
    return;
  }
  QMimeDatabase mimeDb;
  const QDir dir(tmpDir);
  const QString rootAbs = QDir::cleanPath(dir.absolutePath());
  const long count = propCount(atts);
  for (long i = 1; i <= count; ++i) {
    IDispatch* a = itemAt(atts, i);
    if (!a) {
      continue;
    }
    QString name = propStr(a, L"FileName");
    if (name.trimmed().isEmpty()) {
      name = QStringLiteral("attachment_%1.bin").arg(i);
    }
    const QString safe = textutil::sanitizeFileName(name);
    const QString path = QDir::cleanPath(
        dir.absoluteFilePath(QStringLiteral("a_%1_%2").arg(i).arg(safe)));
    const bool inside =
        path.startsWith(rootAbs + QLatin1Char('/')) && path.size() > 1;
    if (!inside) {
      a->Release();
      continue;
    }
    VARIANT arg;
    VariantInit(&arg);
    arg.vt = VT_BSTR;
    arg.bstrVal = SysAllocString(
        reinterpret_cast<const wchar_t*>(path.utf16()));
    VARIANT res;
    VariantInit(&res);
    outlookcom::win::pst::invokeNamed(a, L"SaveAsFile", DISPATCH_METHOD,
                                      &arg, 1, &res);
    SysFreeString(arg.bstrVal);
    VariantClear(&res);
    QFile f(path);
    if (f.open(QIODevice::ReadOnly)) {
      RawAttachment ra;
      ra.name = safe;
      ra.data = f.readAll();
      ra.mime = mimeDb.mimeTypeForFileNameAndData(safe, ra.data).name();
      mail->attachments.append(ra);
    }
    a->Release();
  }
  atts->Release();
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
  Q_UNUSED(storeId);
  if (!m_ns || !out) {
    return pstbackup::makeNotRunningError();
  }
  VARIANT arg;
  VariantInit(&arg);
  arg.vt = VT_BSTR;
  arg.bstrVal = SysAllocString(
      reinterpret_cast<const wchar_t*>(ref.entryId.utf16()));
  VARIANT res;
  const outlookcom::win::pst::ComCall r =
      outlookcom::win::pst::invokeNamed(
          m_ns, L"GetItemFromID",
          DISPATCH_METHOD | DISPATCH_PROPERTYGET, &arg, 1, &res);
  SysFreeString(arg.bstrVal);
  if (r.hr != S_OK) {
    VariantClear(&res);
    return outlookcom::win::pst::mapComFailure(r.hr, r.description, false);
  }
  IDispatch* item = outlookcom::win::pst::takeDisp(&res);
  if (!item) {
    return pstbackup::makeIoError(
        QStringLiteral("PST 메일을 열지 못했습니다."));
  }
  readBody(item, out);
  QTemporaryDir tmp;
  if (tmp.isValid()) {
    readAttachments(item, tmp.path(), out);
  }
  item->Release();
  if (out->subject.trimmed().isEmpty() && out->bodyHtml.isEmpty() &&
      out->bodyText.isEmpty() && out->attachments.isEmpty()) {
    return pstbackup::makeIoError(
        QStringLiteral("PST 메일 내용이 비어 있습니다: %1").arg(ref.subject));
  }
  return pstbackup::Error();
}

#endif
