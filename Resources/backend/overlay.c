// Windows backend for activate-linux. The manager starts it without a console.
#include <math.h>
#include "options.h"
#include "log.h"
#include "gdi/gdi.h"
#include <windows.h>

BOOL draw_overlay(HWND hwnd, POINT position, SIZE size);

static HWND overlay;
static const UINT raise_flags = SWP_NOACTIVATE | SWP_NOMOVE | SWP_NOSIZE;

// Another topmost window can move ahead of us when the foreground changes.
static void CALLBACK foreground_changed(HWINEVENTHOOK hook, DWORD event, HWND foreground,
                                       LONG object, LONG child, DWORD thread, DWORD time) {
    if (overlay && foreground && foreground != overlay)
        SetWindowPos(overlay, HWND_TOPMOST, 0, 0, 0, 0, raise_flags);
}

static BOOL render(HWND hwnd) {
    RECT area;
    if (!SystemParametersInfoW(SPI_GETWORKAREA, 0, &area, 0))
        return FALSE;

    double width = options.overlay_width * (double)options.scale;
    double height = options.overlay_height * (double)options.scale;
    // Bound the 32-bit surface before converting dimensions or allocating memory.
    if (!isfinite(width) || !isfinite(height) || options.scale <= 0 ||
        width < 1 || height < 1 || width > 16384 || height > 16384 ||
        width * height > 16777216)
        return FALSE;

    SIZE size = {(LONG)width, (LONG)height};
    POINT pos = {area.right - size.cx, area.bottom - size.cy};
    return draw_overlay(hwnd, pos, size);
}

static LRESULT CALLBACK window_proc(HWND hwnd, UINT message, WPARAM wp, LPARAM lp) {
    switch (message) {
        case WM_DISPLAYCHANGE:
        case WM_SETTINGCHANGE:
            if (message == WM_DISPLAYCHANGE || wp == SPI_SETWORKAREA)
                render(hwnd);
            return 0;
        case WM_DESTROY:
            PostQuitMessage(0);
            return 0;
    }
    return DefWindowProcA(hwnd, message, wp, lp);
}

int gdi_backend_start(void) {
    WNDCLASSA cls = {0};
    cls.hInstance = GetModuleHandleW(NULL);
    cls.lpfnWndProc = window_proc;
    cls.lpszClassName = WINDOW_CLASS;
    if (!RegisterClassA(&cls))
        return EXIT_FAILURE;

    DWORD styles = WS_EX_LAYERED | WS_EX_TRANSPARENT | WS_EX_TOOLWINDOW |
                   WS_EX_NOACTIVATE | WS_EX_TOPMOST;
    overlay = CreateWindowExA(styles, WINDOW_CLASS, WINDOW_CLASS, WS_POPUP,
                              0, 0, 0, 0, NULL, NULL, cls.hInstance, NULL);
    // Publish the first frame before showing the window to avoid a blank rectangle.
    if (!overlay || !render(overlay) ||
        !SetWindowPos(overlay, HWND_TOPMOST, 0, 0, 0, 0, raise_flags | SWP_SHOWWINDOW)) {
        __error__("Cannot display overlay. Check size and scale (Win32 %lu).\n", GetLastError());
        return EXIT_FAILURE;
    }

    HWINEVENTHOOK hook = SetWinEventHook(EVENT_SYSTEM_FOREGROUND, EVENT_SYSTEM_FOREGROUND,
        NULL, foreground_changed, 0, 0, WINEVENT_OUTOFCONTEXT | WINEVENT_SKIPOWNPROCESS);
    MSG msg;
    int result;
    while ((result = GetMessageW(&msg, NULL, 0, 0)) > 0)
        DispatchMessageW(&msg);
    if (hook)
        UnhookWinEvent(hook);
    return result < 0 ? EXIT_FAILURE : EXIT_SUCCESS;
}

int gdi_backend_kill_running(void) {
    HWND hwnd = FindWindowA(WINDOW_CLASS, NULL);
    if (hwnd)
        PostMessageW(hwnd, WM_CLOSE, 0, 0);
    return 0;
}
