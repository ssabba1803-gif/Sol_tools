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
#include "core/PstAttachCount.h"
#include "core/PstTypes.h"
#include "core/TextUtil.h"

namespace pstimport {
namespace {

using outlookcom::win::itemAt;
using outlookcom::win::propCount;
using outlookcom::win::propObj;
using outlookcom::win::propStr;

pstbackup::Error attachmentError(const QString& what,
                                 const QString& detail) {
  const QString why = detail.trimmed().isEmpty()
                          ? QStringLiteral("Outlook이 첨부 저장을 거부했습니다")
                          : detail.trimmed();
  return pstbackup::makeError(
      pstbackup::ErrorCode::IoError,
      QStringLiteral("PST 첨부 파일을 추출하지 못했습니다"),
      QStringLiteral("%1: %2").arg(what, why),
      QStringLiteral("Classic Outlook을 다시 실행한 뒤 같은 .pst를 다시 "
                     "불러오세요. 이 메일은 성공으로 기록하지 않아 다음 "
                     "불러오기에서 다시 시도합니다."));
}

QString comDetail(const outlookcom::win::pst::ComCall& r) {
  if (!r.description.trimmed().isEmpty()) {
    return r.description.trimmed();
  }
  return QStringLiteral("HRESULT %1").arg(
      static_cast<unsigned long>(r.hr), 8, 16, QLatin1Char('0'));
}

// Saves one attachment through Attachments.Item(i).SaveAsFile into `dir` and
// reads it back; any failure is returned instead of skipped.
pstbackup::Error saveOne(IDispatch* a, long idx, const QDir& dir,
                         const QString& rootAbs, QMimeDatabase* mimeDb,
                         RawMail* mail) {
  QString name = propStr(a, L"FileName");
  if (name.trimmed().isEmpty()) {
    name = QStringLiteral("attachment_%1.bin").arg(idx);
  }
  const QString safe = textutil::sanitizeFileName(name);
  const QString file = QStringLiteral("a_%1_%2").arg(idx).arg(safe);
  const QString path = QDir::cleanPath(dir.absoluteFilePath(file));
  const bool inside =
      path.startsWith(rootAbs + QLatin1Char('/')) && path.size() > 1;
  if (!inside) {
    return attachmentError(safe, QStringLiteral("안전한 임시 경로를 만들지 "
                                                "못했습니다"));
  }
  VARIANT arg;
  VariantInit(&arg);
  arg.vt = VT_BSTR;
  arg.bstrVal = SysAllocString(
      reinterpret_cast<const wchar_t*>(path.utf16()));
  VARIANT res;
  VariantInit(&res);
  const outlookcom::win::pst::ComCall r = outlookcom::win::pst::invokeNamed(
      a, L"SaveAsFile", DISPATCH_METHOD, &arg, 1, &res);
  SysFreeString(arg.bstrVal);
  VariantClear(&res);
  if (r.hr != S_OK) {
    return attachmentError(safe, comDetail(r));
  }
  QFile f(path);
  if (!f.open(QIODevice::ReadOnly)) {
    return attachmentError(safe, QStringLiteral("임시 파일을 열지 못했습니다"));
  }
  RawAttachment ra;
  ra.name = safe;
  ra.data = f.readAll();
  if (f.error() != QFileDevice::NoError) {
    return attachmentError(safe, QStringLiteral("임시 파일을 읽지 못했습니다"));
  }
  ra.mime = mimeDb->mimeTypeForFileNameAndData(safe, ra.data).name();
  mail->attachments.append(ra);
  return pstbackup::Error();
}

}  // namespace

pstbackup::Error readPstAttachments(IDispatch* item, RawMail* mail) {
  IDispatch* atts = propObj(item, L"Attachments");
  if (!atts) {
    return attachmentError(QStringLiteral("첨부 목록"),
                           QStringLiteral("첨부 목록을 열지 못했습니다"));
  }
  long count = 0;
  const bool countOk = propCount(atts, &count);
  const pstimport::AttachCountAction action =
      pstimport::classifyAttachCount(countOk, count);
  if (action == pstimport::AttachCountAction::Fail) {
    atts->Release();
    return attachmentError(
        QStringLiteral("첨부 목록"),
        QStringLiteral("첨부 개수(Attachments.Count)를 확인하지 "
                       "못했습니다"));
  }
  if (action == pstimport::AttachCountAction::Skip) {
    atts->Release();
    return pstbackup::Error();
  }
  QTemporaryDir tmp;
  if (!tmp.isValid()) {
    atts->Release();
    return attachmentError(
        QStringLiteral("임시 폴더"),
        QStringLiteral("첨부를 저장할 임시 폴더를 만들지 못했습니다"));
  }
  QMimeDatabase mimeDb;
  const QDir dir(tmp.path());
  const QString rootAbs = QDir::cleanPath(dir.absolutePath());
  pstbackup::Error err;
  for (long i = 1; i <= count; ++i) {
    IDispatch* a = itemAt(atts, i);
    if (!a) {
      err = attachmentError(QStringLiteral("첨부 %1").arg(i),
                            QStringLiteral("첨부 항목을 열지 못했습니다"));
      break;
    }
    err = saveOne(a, i, dir, rootAbs, &mimeDb, mail);
    a->Release();
    if (!err.ok()) {
      break;
    }
  }
  atts->Release();
  return err;
}

}  // namespace pstimport
#endif
