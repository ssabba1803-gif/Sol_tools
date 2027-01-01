#pragma once

class MainWindow;
class QString;

namespace smokeutil {

// Extra v1.3 captures: 3-group sidebar, read/unread rows, attachments above
// the body, the double-click mail window, the AI test chat and the account
// tab without IMAP. Returns the number of failed checks.
int extendedShots(MainWindow& w, qint64 importantId, const QString& outDir);

// v1.4 captures: multi-selection, right-click menu, 첨부 "전체 저장".
int v14Shots(MainWindow& w, qint64 importantId, const QString& outDir);

// v1.5 captures: charcoal main + flag/filters, AI chat drawer + action card.
int v15Shots(MainWindow& w, qint64 importantId, const QString& outDir);

}  // namespace smokeutil
