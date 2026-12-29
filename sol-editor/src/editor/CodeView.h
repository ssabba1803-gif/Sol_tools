#pragma once

#include <QVector>
#include <QWidget>

#include "EditorWidget.h"
#include "core/SearchTypes.h"

class FindBar;
class GotoBar;
class SearchService;
class QTimer;

// Editor + floating find/replace and go-to-line overlays.
class CodeView : public QWidget {
    Q_OBJECT
public:
    explicit CodeView(QWidget* parent = nullptr);
    ~CodeView() override;

    EditorWidget* editor() const { return m_editor; }
    FindBar* findBar() const { return m_find; }
    GotoBar* gotoBar() const { return m_goto; }
    void openFind(bool withReplace);
    void openGoto();
    void closeOverlays();
    int searchHitCount() const { return m_hits.size(); }
    int currentHitIndex() const { return m_current; }

signals:
    void saveRequested();
    void closeRequested();

protected:
    void resizeEvent(QResizeEvent* event) override;

private slots:
    void onQueryChanged(const QString& text, bool caseSensitive);
    void onSearchFound(const SearchOutcome& outcome);
    void onNext();
    void onPrev();
    void onReplaceOne();
    void onReplaceAll();
    void onFindClosed();
    void onGotoLine(int line);
    void onDocEdited();

private:
    void layoutOverlays();
    void doSearch();
    void rebuildHits(const QVector<MatchPos>& matches);
    void selectCurrent();
    void refreshSync();
    SearchHit toHit(const MatchPos& m) const;

    EditorWidget* m_editor = nullptr;
    FindBar* m_find = nullptr;
    GotoBar* m_goto = nullptr;
    SearchService* m_search = nullptr;
    QTimer* m_debounce = nullptr;
    QVector<SearchHit> m_hits;
    int m_current = -1;
    QString m_needle;
    bool m_case = false;
    bool m_reselect = true;
    bool m_truncated = false;
    bool m_internal = false;
    bool m_hasSearched = false;
    quint64 m_reqId = 0;
};
