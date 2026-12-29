#pragma once
#include <QHash>
#include <QPlainTextEdit>
#include <QStringList>
#include <memory>
#include "EditorOverlay.h"
#include "core/HighlightColors.h"
#include "core/TextIo.h"
#include "core/TokenIndex.h"
#include "highlight/HighlighterFactory.h"
struct SearchHit { int block = 0; int col = 0; int len = 0; int pos = 0; };
struct MultiCaret { int line = 0, col = 0, len = 0; };
class LineNumberArea; class TokenIndexService; class QTimer;
class QEvent; struct EditorExtras;
class EditorWidget : public QPlainTextEdit {
    Q_OBJECT
public:
    static constexpr int kMinFontPx = 9;
    static constexpr int kMaxFontPx = 28;
    static constexpr int kDefaultFontPx = 13;
    explicit EditorWidget(QWidget* parent = nullptr); ~EditorWidget() override;
    void setDocumentInfo(const QString& path, DocKind kind);
    void setLoadedText(const QString& text, bool crlf, TextEncoding encoding,
                       const QVector<bool>& lineEndings = QVector<bool>());
    void setBinaryNotice(const QString& message);
    QString filePath() const { return m_path; }
    void setFilePath(const QString& path) { m_path = path; }
    DocKind kind() const { return m_kind; }
    bool isCrlf() const { return m_crlf; }
    TextEncoding encoding() const { return m_encoding; }
    void setEncoding(TextEncoding e) { m_encoding = e; }
    const QVector<bool>& lineEndings() const { return m_lineEndings; }
    bool isBinary() const { return m_binary; }
    QString binaryMessage() const { return m_binaryMessage; }
    bool isLargeMode() const { return m_largeMode; }
    quint64 docVersion() const { return m_version; }
    bool hasHighlighter() const { return m_highlighter != nullptr; }
    bool hasMultiCursor() const { return !m_multi.isEmpty(); }
    int multiCursorCount() const { return m_multi.size() + 1; }
    QVector<MultiCaret> extraCarets() const { return m_multi; }
    void clearMultiCursor(); void clearSearchHits();
    void selectColumnBlock(int anchorLine, int anchorCol, int curLine);
    bool alignRtl(); bool handleActionKey(QKeyEvent* event);
    int fontSize() const { return m_fontPx; } void setFontSize(int px);
    void resetFontSize(); void rehighlightNow();
    int lineNumberAreaWidth() const; void paintLineNumbers(QPaintEvent* event);
    void setTokenHighlight(const QString& token);
    QString tokenHighlight() const { return m_tempToken; }
    void addBoxHighlight(const QString& token, BoxColor color);
    void removeBoxHighlight(const QString& token); void clearBoxHighlights();
    bool hasBoxHighlight(const QString& token) const;
    QVector<QPair<QString, BoxColor>> boxHighlights() const { return m_boxes; }
    void setSearchHits(const QVector<SearchHit>& hits, int current);
    int searchHitCount() const { return m_searchHits.size(); }
    QString tokenAtPosition(const QPoint& pos) const;
    QVector<TokenOccurrence> occurrences(const QString& token) const;
    int cursorLine() const { return textCursor().blockNumber(); }
    int cursorColumn() const { return textCursor().positionInBlock(); }
    void goToLine(int line1); void selectRange(int block, int col, int len);
    void refreshDecorations(); qint64 fileSize() const { return m_fileSize; }
    void setFileStamp(qint64 mt, qint64 sz) { m_mtimeMs = mt; m_fileSize = sz; }
    qint64 fileMtimeMs() const { return m_mtimeMs; }
    // v1.2: bookmarks, diff overlay, hover mini-tip.
    void toggleBookmark(); void gotoNextBookmark(bool forward);
    void addVerticalCursor(int delta); void moveCurrentLine(int delta);
    void toggleComment(); void selectNextOccurrence();
    void duplicateLines(int delta); void deleteLines();
    bool isBookmarked(int line) const; void setBookmarks(const QVector<int>&);
    QVector<int> bookmarks() const; void clearBookmarks();
    void setOverlay(OverlayPtr overlay);
    void setModuleSources(std::shared_ptr<const QHash<QString, QString>> m);
    void showHoverAt(int line, int col); void hideHover();
    bool hoverVisible() const; QString hoverText() const;
    void updateHoverFromMouse(const QPoint& pos);
signals:
    void saveRequested(); void findRequested(bool withReplace);
    void findNextRequested(bool backwards); void gotoRequested();
    void closeRequested(); void fontSizeChanged(int px);
    void tokenHighlighted(const QString& token, int count);
    void cursorMoved(int line1, int col1); void indexReadyChanged(bool ready);
    void noticeRequested(const QString& message);
    void definitionRequested(const QString& token, int line, int col, int len);
protected:
    void resizeEvent(QResizeEvent* event) override;
    void keyPressEvent(QKeyEvent* event) override;
    void wheelEvent(QWheelEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void mouseReleaseEvent(QMouseEvent* event) override;
    void mouseDoubleClickEvent(QMouseEvent* event) override;
    void contextMenuEvent(QContextMenuEvent* event) override;
    void paintEvent(QPaintEvent* event) override;
    void leaveEvent(QEvent* event) override;
private slots:
    void onUpdateRequest(const QRect& rect, int dy); void updateGutterWidth();
    void onTextChanged(); void onCursorPositionChanged();
    void onIndexBuilt(quint64 version,
                      std::shared_ptr<const TokenIndex> index);
private:
    friend class LineNumberArea;
    void setupPalette(); void applyFont(); void rebuildOccurrenceCache();
    bool visibleLineRange(int* firstLine, int* lastLine) const;
    QVector<QTextEdit::ExtraSelection> buildSelections() const;
    void paintBoxHighlights(); void paintMultiCursors();
    void flushGutterUpdate(); void scheduleIndexRebuild();
    void startIndexTask(); void initHoverExtras(); void onHoverTick();
    void paintGutterMarks(QPainter& p, int blockNumber, int top, int h);
    QColor gutterNumberColor(int blockNumber, const QColor& normal) const;
    const OverlayLine* overlayFor(int line) const;
    void appendOverlaySelections(QVector<QTextEdit::ExtraSelection>& list,
                                 int firstLine, int lastLine) const;
    bool handleShortcut(QKeyEvent* e); bool handlePlainKey(QKeyEvent* e);
    bool handleMultiKey(QKeyEvent* e); bool handleMultiCtrl(QKeyEvent* e);
    bool handleMultiNav(QKeyEvent* e);
    QVector<MultiCaret> allCarets() const;
    int caretPosition(const MultiCaret& c) const;
    QVector<MultiCaret> caretsFromPositions(const QVector<int>& pos) const;
    void applyMultiTexts(const QVector<MultiCaret>& carets,
                         const QStringList& texts);
    void applyMultiInsert(const QString& text);
    void applyMultiBackspace(bool forward);
    void applyMultiCopy(); void applyMultiCut(); void applyMultiPaste();
    void moveMultiCarets(int dLine, int dCol);
    void setAllCarets(QVector<MultiCaret> carets);
    void cutCurrentLine(); void copyCurrentLine();
    void indentSelection(bool outdent); void insertNewlineWithIndent();
    LineNumberArea* m_gutter = nullptr;
    EditorExtras* m_extra = nullptr;
    QString m_path;
    DocKind m_kind = DocKind::Plain;
    bool m_crlf = false;
    TextEncoding m_encoding = TextEncoding::Utf8;
    bool m_docReady = false, m_binary = false, m_largeMode = false;
    bool m_loading = false, m_inRefresh = false;
    int m_fontPx = kDefaultFontPx, m_currentHit = -1;
    quint64 m_version = 0;
    qint64 m_mtimeMs = -1, m_fileSize = -1;
    QSyntaxHighlighter* m_highlighter = nullptr;
    QString m_tempToken, m_binaryMessage;
    QVector<QPair<QString, BoxColor>> m_boxes;
    QVector<SearchHit> m_searchHits;
    std::shared_ptr<const TokenIndex> m_index;
    QHash<QString, QVector<TokenOccurrence>> m_occCache;
    TokenIndexService* m_indexService = nullptr;
    QTimer* m_indexTimer = nullptr; QVector<MultiCaret> m_multi;
    bool m_colDragging = false, m_gutterFlushScheduled = false;
    bool m_pendingFullRefresh = false;
    int m_colAnchorLine = 0, m_colAnchorCol = 0; QRect m_gutterDirty;
    QVector<bool> m_lineEndings;
};
