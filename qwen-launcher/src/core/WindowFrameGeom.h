#pragma once

// Pure geometry for the Windows frameless window frame: maximize bounds
// (work area, so a vertical Windhawk taskbar on any edge is never covered)
// and the DPI-scaled 8-direction resize/caption hit test.
namespace winframe {

struct Rect {
    int x = 0;
    int y = 0;
    int w = 0;
    int h = 0;
};

struct MaxInfo {
    int x = 0;
    int y = 0;
    int w = 0;
    int h = 0;
};

enum class Hit {
    Client,
    Caption,
    Left,
    Right,
    Top,
    Bottom,
    TopLeft,
    TopRight,
    BottomLeft,
    BottomRight,
};

// WM_GETMINMAXINFO: ptMaxPosition is relative to the monitor origin and
// ptMaxSize is the work-area size (taskbar on any edge excluded).
MaxInfo maxInfoFor(const Rect& monitor, const Rect& work);

// WM_NCCALCSIZE when maximized: clamps the proposed window rectangle to the
// monitor work area (left/right/top/bottom taskbar aware).
Rect clampToWork(const Rect& proposed, const Rect& work);

// Resize border thickness in pixels for the given DPI (8px at 96 DPI,
// rounded, never below 4px).
int resizeBorder(int dpi);

// Window-local pixel hit test. Maximized windows have no resize border.
Hit frameHitTest(int x, int y, int w, int h, int border, bool maximized);

// Full hit priority: interactive controls (buttons, fields, tabs) always stay
// Client so capsule buttons remain clickable when maximized; then the resize
// border (restored windows only); then the caption band.
Hit resolveFrameHit(bool interactive, bool caption, int x, int y, int w,
                    int h, int border, bool maximized);

}  // namespace winframe
