#include <QFileInfo>
#include <QLabel>
#include <QScrollBar>
#include <QToolButton>

#include "DiffView.h"
#include "editor/EditorWidget.h"

void DiffView::recompute()
{
    m_result = computeDiff(m_leftText, m_rightText, m_mode, m_ignoreWs);
    m_leftToRow = QVector<int>(diffSplitLines(m_leftText).size(), -1);
    m_rightToRow = QVector<int>(diffSplitLines(m_rightText).size(), -1);
    for (int i = 0; i < m_result.rows.size(); ++i) {
        const DiffRow& r = m_result.rows.at(i);
        if (r.left >= 0 && r.left < m_leftToRow.size()) {
            m_leftToRow[r.left] = i;
        }
        if (r.right >= 0 && r.right < m_rightToRow.size()) {
            m_rightToRow[r.right] = i;
        }
    }
    const bool none = m_result.blocks.isEmpty();
    if (none) {
        m_blockIndex = -1;
    } else if (m_blockIndex >= m_result.blocks.size()) {
        m_blockIndex = m_result.blocks.size() - 1;
    }
    applyOverlays();
    updateHeader();
}

void DiffView::applyOverlays()
{
    auto leftMap = std::make_shared<OverlayMap>();
    auto rightMap = std::make_shared<OverlayMap>();
    const QColor lBar(0xE5, 0x48, 0x4D);
    const QColor lBg(0xE5, 0x48, 0x4D, 46);
    const QColor lSpan(0xE5, 0x48, 0x4D, 135);
    const QColor rBar(0x3F, 0xB9, 0x50);
    const QColor rBg(0x3F, 0xB9, 0x50, 46);
    const QColor rSpan(0x3F, 0xB9, 0x50, 135);
    for (const DiffRow& row : m_result.rows) {
        if (row.kind == DiffKind::Equal) {
            continue;
        }
        const bool leftDiff = row.left >= 0
            && row.kind != DiffKind::Added;
        const bool rightDiff = row.right >= 0
            && row.kind != DiffKind::Removed;
        if (leftDiff) {
            OverlayLine ol;
            ol.bg = lBg;
            ol.bar = lBar;
            ol.spanBg = lSpan;
            for (const DiffSpan& sp : row.leftSpans) {
                ol.spans.append(OverlaySpan{ sp.start, sp.len });
            }
            leftMap->insert(row.left, ol);
        }
        if (rightDiff) {
            OverlayLine ol;
            ol.bg = rBg;
            ol.bar = rBar;
            ol.spanBg = rSpan;
            for (const DiffSpan& sp : row.rightSpans) {
                ol.spans.append(OverlaySpan{ sp.start, sp.len });
            }
            rightMap->insert(row.right, ol);
        }
    }
    m_left->setOverlay(leftMap);
    m_right->setOverlay(rightMap);
}

void DiffView::updateHeader()
{
    const QString ln = m_leftPath.isEmpty()
        ? QStringLiteral("(비어 있음)") : QFileInfo(m_leftPath).fileName();
    const QString rn = m_rightPath.isEmpty()
        ? QStringLiteral("(비어 있음)") : QFileInfo(m_rightPath).fileName();
    m_title->setText(QStringLiteral("%1 ↔ %2").arg(ln, rn));
    const int n = m_result.blocks.size();
    QString badge = n == 0 ? QStringLiteral("차이 없음")
                           : QStringLiteral("차이 %1곳").arg(n);
    if (n > 0 && m_blockIndex >= 0) {
        badge += QStringLiteral(" · %1/%2").arg(m_blockIndex + 1).arg(n);
    }
    m_badge->setText(badge);
    m_prevBtn->setEnabled(n > 0);
    m_nextBtn->setEnabled(n > 0);
    const QString lPath = m_leftPath.isEmpty()
        ? QStringLiteral("파일 없음") : m_leftPath;
    const QString rPath = m_rightPath.isEmpty()
        ? QStringLiteral("파일 없음") : m_rightPath;
    const QString hint = QStringLiteral("  (드래그&드롭 교체 가능)");
    m_leftPathLabel->setText(lPath + hint);
    m_rightPathLabel->setText(rPath + hint);
    m_leftPathLabel->setToolTip(lPath);
    m_rightPathLabel->setToolTip(rPath);
}
