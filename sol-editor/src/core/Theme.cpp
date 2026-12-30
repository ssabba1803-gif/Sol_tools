#include "Theme.h"

#include <QApplication>
#include <QFontDatabase>
#include <QHash>
#include <QPainter>
#include <QPainterPath>
#include <QPalette>
#include <QPixmap>

#include "FileKinds.h"

static void initSolEditorResources()
{
    Q_INIT_RESOURCE(sol_editor);
}

QColor Theme::color(const char* hex)
{
    return QColor(QString::fromLatin1(hex));
}

void Theme::apply(QApplication& app)
{
    app.setStyle(QStringLiteral("Fusion"));
    QPalette pal;
    pal.setColor(QPalette::Window, color(kBg));
    pal.setColor(QPalette::WindowText, color(kText));
    pal.setColor(QPalette::Base, color(kBg));
    pal.setColor(QPalette::AlternateBase, color(kZebra));
    pal.setColor(QPalette::ToolTipBase, color(kPanel));
    pal.setColor(QPalette::ToolTipText, color(kText));
    pal.setColor(QPalette::Text, color(kText));
    pal.setColor(QPalette::Button, color(kPanel));
    pal.setColor(QPalette::ButtonText, color(kText));
    pal.setColor(QPalette::BrightText, Qt::white);
    pal.setColor(QPalette::Highlight, color("#8B5CF6"));
    pal.setColor(QPalette::HighlightedText, Qt::white);
    pal.setColor(QPalette::PlaceholderText, color("#6E6E77"));
    pal.setColor(QPalette::Link, color(kAccentLight));
    pal.setColor(QPalette::Mid, color("#3A3A44"));
    pal.setColor(QPalette::Dark, color("#151518"));
    app.setPalette(pal);
    QFont font = app.font();
    font.setFamilies({QStringLiteral("Arial Narrow"),
                      QStringLiteral("Pretendard"),
                      QStringLiteral("Malgun Gothic")});
    app.setFont(font);
    app.setStyleSheet(styleSheet());
    app.setWindowIcon(appIcon());
}

QIcon Theme::appIcon()
{
    static const QIcon icon = [] {
        initSolEditorResources();
        QIcon res;
        res.addFile(QStringLiteral(":/icons/sol_editor_256.png"));
        res.addFile(QStringLiteral(":/icons/sol_editor.ico"));
        if (!res.availableSizes().isEmpty()) {
            return res;
        }
        QPixmap pm(64, 64);
        pm.fill(Qt::transparent);
        QPainter p(&pm);
        p.setRenderHint(QPainter::Antialiasing, true);
        QLinearGradient grad(0, 0, 64, 64);
        grad.setColorAt(0.0, QColor(0xA7, 0x8B, 0xFA));
        grad.setColorAt(1.0, QColor(0x6D, 0x3F, 0xE0));
        p.setPen(Qt::NoPen);
        p.setBrush(grad);
        p.drawRoundedRect(2, 2, 60, 60, 15, 15);
        QFont f = fixedFont();
        f.setPixelSize(36);
        f.setBold(true);
        p.setFont(f);
        p.setPen(Qt::white);
        p.drawText(QRect(2, 0, 60, 62), Qt::AlignCenter, QStringLiteral("S"));
        return QIcon(pm);
    }();
    return icon;
}

QIcon Theme::fileIcon(bool isDir, DocKind kind)
{
    static QHash<int, QIcon> cache;
    const int key = (isDir ? 100 : 0) + static_cast<int>(kind);
    const auto it = cache.constFind(key);
    if (it != cache.constEnd()) {
        return it.value();
    }
    QPixmap pm(16, 16);
    pm.fill(Qt::transparent);
    QPainter p(&pm);
    p.setRenderHint(QPainter::Antialiasing, true);
    p.setPen(Qt::NoPen);
    if (isDir) {
        p.setBrush(QColor(QStringLiteral("#8B5CF6")));
        p.drawRoundedRect(QRectF(1.0, 2.0, 7.0, 4.0), 1.2, 1.2);
        p.setBrush(QColor(QStringLiteral("#A78BFA")));
        p.drawRoundedRect(QRectF(1.0, 4.0, 14.0, 10.0), 2.4, 2.4);
    } else {
        QColor c(QStringLiteral("#7A7A85"));
        if (kind == DocKind::Verilog) {
            c = QColor(0x56, 0x9C, 0xD6);
        } else if (kind == DocKind::Makefile) {
            c = QColor(0xF3, 0x9C, 0x4A);
        } else if (kind == DocKind::Markdown) {
            c = QColor(0x4E, 0xC9, 0xB0);
        }
        p.setBrush(c);
        p.drawRoundedRect(QRectF(3.0, 1.5, 10.0, 13.0), 2.4, 2.4);
        p.setBrush(QColor(255, 255, 255, 70));
        p.drawRoundedRect(QRectF(5.0, 4.0, 6.0, 1.4), 0.7, 0.7);
        p.drawRoundedRect(QRectF(5.0, 7.0, 6.0, 1.4), 0.7, 0.7);
    }
    p.end();
    const QIcon icon(pm);
    cache.insert(key, icon);
    return icon;
}

QFont Theme::fixedFont()
{
    static const QString family = [] {
        const QStringList candidates = {
            QStringLiteral("JetBrains Mono"), QStringLiteral("Consolas"),
            QStringLiteral("D2Coding"), QStringLiteral("Cascadia Mono"),
            QStringLiteral("DejaVu Sans Mono"),
            QStringLiteral("Liberation Mono"),
            QStringLiteral("Noto Sans Mono"),
        };
        const QStringList families = QFontDatabase::families();
        for (const QString& name : candidates) {
            if (families.contains(name)) {
                return name;
            }
        }
        return QFontDatabase::systemFont(QFontDatabase::FixedFont).family();
    }();
    QFont f(family);
    f.setStyleHint(QFont::Monospace);
    f.setFixedPitch(true);
    return f;
}
