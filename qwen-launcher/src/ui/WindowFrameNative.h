#pragma once

#include <QAbstractNativeEventFilter>
#include <QByteArray>
#include <QObject>
#include <QPoint>
#include <QStringList>
#include <QWidget>

// Windows frameless frame helper for Qt::FramelessWindowHint windows.
// Keeps WS_THICKFRAME/WS_MAXIMIZEBOX/WS_MINIMIZEBOX/WS_CAPTION so Win+Arrow
// snap works, clamps maximize/restore to the monitor work area (vertical or
// horizontal taskbar aware), reports the DPI-scaled 8-direction resize border
// and turns the top title row into a native HTCAPTION drag surface.
// On non-Windows platforms this is a no-op stub.
class WindowFrameNative : public QObject, public QAbstractNativeEventFilter {
    Q_OBJECT
public:
    WindowFrameNative(QWidget* window, const QStringList& captionWidgets);
    ~WindowFrameNative() override;
    bool nativeEventFilter(const QByteArray& eventType, void* message,
                           qintptr* result) override;

signals:
    // Emitted as soon as Windows reports SIZE_MAXIMIZED / SIZE_RESTORED so
    // the Qt layout can switch to 0px margins without waiting for Qt's
    // WindowStateChange event.
    void maximizedChanged(bool maximized);

private:
    bool handleNcCalcSize(void* message, qintptr* result);
    bool handleGetMinMaxInfo(void* message, qintptr* result);
    bool handleNcHitTest(void* message, qintptr* result);
    void handleSize(void* message, qintptr* result);
    void handleWindowPosChanging(void* message, qintptr* result);
    void ensureNativeFrame();

    QWidget* m_window = nullptr;
    QStringList m_captionNames;
    quintptr m_hwnd = 0;
    bool m_maximized = false;
    bool m_adjusting = false;
};

// True when the logical window-local point is over an interactive control
// (button, tab, text field, view...), which must stay HTCLIENT.
bool windowFrameIsInteractive(QWidget* window, const QPoint& localPos);

// True when the local point is inside one of the visible caption widgets
// (by objectName) and not over an interactive child.
bool windowFrameAllowsCaption(QWidget* window,
                              const QStringList& captionObjectNames,
                              const QPoint& localPos);
