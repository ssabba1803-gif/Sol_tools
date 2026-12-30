#include "ui/WindowFrameNative.h"

#include <QAbstractButton>
#include <QAbstractScrollArea>
#include <QAbstractSlider>
#include <QAbstractSpinBox>
#include <QApplication>
#include <QComboBox>
#include <QLineEdit>
#include <QTabBar>

#include "ui/WindowFrameWinUtil.h"

#ifdef Q_OS_WIN
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

namespace {

bool isInteractiveWidget(QWidget* w, QWidget* window,
                         const QPoint& localPos) {
    if (qobject_cast<QAbstractButton*>(w) || qobject_cast<QLineEdit*>(w) ||
        qobject_cast<QComboBox*>(w) ||
        qobject_cast<QAbstractScrollArea*>(w) ||
        qobject_cast<QAbstractSpinBox*>(w) ||
        qobject_cast<QAbstractSlider*>(w)) {
        return true;
    }
    QTabBar* tabBar = qobject_cast<QTabBar*>(w);
    if (!tabBar) {
        return false;
    }
    const QPoint tabPos = tabBar->mapFrom(window, localPos);
    return tabBar->tabAt(tabPos) >= 0;
}

}  // namespace

bool windowFrameIsInteractive(QWidget* window, const QPoint& localPos) {
    QWidget* child = window ? window->childAt(localPos) : nullptr;
    while (child && child != window) {
        if (isInteractiveWidget(child, window, localPos)) {
            return true;
        }
        child = child->parentWidget();
    }
    return false;
}

bool windowFrameAllowsCaption(QWidget* window,
                              const QStringList& captionObjectNames,
                              const QPoint& localPos) {
    if (!window) {
        return false;
    }
    bool inside = false;
    for (const QString& name : captionObjectNames) {
        QWidget* w = window->findChild<QWidget*>(name);
        if (!w || !w->isVisible()) {
            continue;
        }
        const QRect band(w->mapTo(window, QPoint(0, 0)), w->size());
        if (band.contains(localPos)) {
            inside = true;
            break;
        }
    }
    if (!inside) {
        return false;
    }
    return !windowFrameIsInteractive(window, localPos);
}

WindowFrameNative::WindowFrameNative(QWidget* window,
                                     const QStringList& captionWidgets)
    : QObject(window), m_window(window), m_captionNames(captionWidgets) {
    if (!window) {
        return;
    }
    m_hwnd = quintptr(window->winId());
#ifdef Q_OS_WIN
    winframe_native::applyFrame(m_hwnd);
    if (qApp) {
        qApp->installNativeEventFilter(this);
    }
#endif
}

WindowFrameNative::~WindowFrameNative() {
#ifdef Q_OS_WIN
    if (qApp) {
        qApp->removeNativeEventFilter(this);
    }
#endif
}

bool WindowFrameNative::nativeEventFilter(const QByteArray& eventType,
                                          void* message, qintptr* result) {
#ifdef Q_OS_WIN
    if (eventType != "windows_generic_MSG" &&
        eventType != "windows_dispatcher_MSG") {
        return false;
    }
    auto* msg = static_cast<MSG*>(message);
    if (!msg || !m_window || quintptr(msg->hwnd) != m_hwnd) {
        return false;
    }
    if (msg->message == WM_NCCALCSIZE) {
        return handleNcCalcSize(message, result);
    }
    if (msg->message == WM_GETMINMAXINFO) {
        return handleGetMinMaxInfo(message, result);
    }
    if (msg->message == WM_NCHITTEST) {
        return handleNcHitTest(message, result);
    }
    if (msg->message == WM_WINDOWPOSCHANGING) {
        handleWindowPosChanging(message, result);
    }
    if (msg->message == WM_SIZE) {
        handleSize(message, result);
    }
    if (msg->message == WM_SHOWWINDOW) {
        ensureNativeFrame();
    }
    return false;
#else
    Q_UNUSED(eventType);
    Q_UNUSED(message);
    Q_UNUSED(result);
    return false;
#endif
}
