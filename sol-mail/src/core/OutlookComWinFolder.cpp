#ifdef _WIN32
#include <windows.h>
#include <ole2.h>

#include "core/OutlookComWinPriv.h"
#include "core/OutlookFetchPolicy.h"

namespace outlookcom {
namespace win {
namespace {

// Accumulates partial problems instead of overwriting the first one, capped
// so a broken folder cannot grow the status text without bound.
void addProblem(QString* err, const QString& msg) {
  if (!err) {
    return;
  }
  if (err->isEmpty()) {
    *err = msg;
    return;
  }
  if (err->size() >= 300) {
    return;
  }
  *err += QStringLiteral(" · ") + msg;
}

}  // namespace

void collectFolder(IDispatch* folder, const QString& name, qint64 sinceMs,
                   const ProgressCallback& progress, QVector<RawMail>* out,
                   QString* err) {
  const QString label = outlookFolderLabel(name);
  if (!folder) {
    addProblem(err, QStringLiteral("%1 폴더를 열지 못했습니다.").arg(label));
    return;
  }
  IDispatch* items = propObj(folder, L"Items");
  if (!items) {
    addProblem(err,
               QStringLiteral("%1 폴더의 메일 목록을 열지 못했습니다.")
                   .arg(label));
    return;
  }
  // Most recent first: an incremental sync can stop at the first old mail
  // and a first sync can stop after the latest N mails.
  const bool sorted = sortReceivedDesc(items);
  long total = 0;
  if (!propCount(items, &total)) {
    addProblem(err, QStringLiteral("%1 폴더의 메일 개수를 확인하지 못했습니다.")
                        .arg(label));
    items->Release();
    return;
  }
  const long cap = outlookFolderLimit(sinceMs, int(total));
  for (long i = 1; i <= cap; ++i) {
    IDispatch* it = itemAt(items, i);
    if (!it) {
      addProblem(err, QStringLiteral("%1 폴더 %2번째 메일을 열지 못했습니다.")
                          .arg(label)
                          .arg(i));
      continue;
    }
    // Per-item error so a problem in one folder does not stop the next one.
    QString itemErr;
    const QVector<RawMail> got = readOutlookItem(
        it, name, QStringLiteral("outlook:"), sinceMs, &itemErr);
    it->Release();
    if (!itemErr.isEmpty()) {
      addProblem(err, QStringLiteral("%1 폴더 %2번째 메일: %3")
                          .arg(label)
                          .arg(i)
                          .arg(itemErr));
      break;
    }
    if (got.isEmpty() && sinceMs > 0 && sorted) {
      break;
    }
    if (got.isEmpty()) {
      continue;
    }
    for (const RawMail& m : got) {
      out->append(m);
    }
    const bool tick = i == cap || (i % 5) == 0;
    if (progress && tick) {
      progress(outlookProgressText(name, int(i), int(cap)));
    }
  }
  if (progress) {
    progress(outlookProgressText(name, int(cap), int(cap)));
  }
  items->Release();
}

}  // namespace win
}  // namespace outlookcom
#endif
