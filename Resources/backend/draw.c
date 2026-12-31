#include <windows.h>
#include <stdint.h>
#include <stdlib.h>
#include "options.h"

static BOOL draw_line(HDC dc, const char *text, int height, int top) {
    if (!*text)
        return TRUE;

    int length = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, text, -1, NULL, 0);
    if (!length)
        return FALSE;
    WCHAR *wide = malloc(length * sizeof(*wide));
    if (!wide)
        return FALSE;
    BOOL ok = FALSE;
    LOGFONTW font = {0};
    if (!MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, text, -1, wide, length))
        goto done;

    GetObjectW(GetStockObject(DEFAULT_GUI_FONT), sizeof(font), &font);
    font.lfHeight = (LONG)(height * options.scale);
    font.lfWeight = options.bold_mode ? FW_BOLD : FW_NORMAL;
    font.lfItalic = options.italic_mode;
    font.lfCharSet = DEFAULT_CHARSET;
    // A grayscale mask avoids ClearType color fringes on an unknown background.
    font.lfQuality = ANTIALIASED_QUALITY;
    if (*options.custom_font && !MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS,
            options.custom_font, -1, font.lfFaceName, LF_FACESIZE))
        goto done;

    HFONT handle = CreateFontIndirectW(&font);
    if (handle) {
        HGDIOBJ previous = SelectObject(dc, handle);
        if (previous) {
            RECT rect = {(LONG)(20 * options.scale), (LONG)(top * options.scale), 0, 0};
            ok = DrawTextW(dc, wide, length - 1, &rect, DT_NOCLIP | DT_NOPREFIX) != 0;
            SelectObject(dc, previous);
        }
        DeleteObject(handle);
    }
done:
    free(wide);
    return ok;
}

static BYTE channel(float value) {
    return value > 0 ? (value >= 1 ? 255 : (BYTE)(value * 255 + 0.5f)) : 0;
}

// GDI writes RGB, not usable alpha. Convert the white-on-black coverage mask
// to premultiplied BGRA. The user's opacity is applied once, by the compositor.
static void colorize(uint32_t *pixels, size_t count, rgba_color color) {
    unsigned r = channel(color.r), g = channel(color.g), b = channel(color.b);
    for (size_t i = 0; i < count; i++) {
        unsigned a = pixels[i] & 255;
        pixels[i] = (a << 24) | (((r * a + 127) / 255) << 16) |
                    (((g * a + 127) / 255) << 8) | ((b * a + 127) / 255);
    }
}

BOOL draw_overlay(HWND hwnd, POINT position, SIZE size) {
    BOOL ok = FALSE;
    BITMAPINFO info = {0};
    info.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    info.bmiHeader.biWidth = size.cx;
    info.bmiHeader.biHeight = -size.cy;
    info.bmiHeader.biPlanes = 1;
    info.bmiHeader.biBitCount = 32;
    info.bmiHeader.biCompression = BI_RGB;
    HDC dc = CreateCompatibleDC(NULL);
    if (!dc)
        return FALSE;

    void *bits = NULL;
    HBITMAP bitmap = CreateDIBSection(dc, &info, DIB_RGB_COLORS, &bits, NULL, 0);
    HGDIOBJ previous = bitmap ? SelectObject(dc, bitmap) : NULL;
    if (previous) {
        size_t count = (size_t)size.cx * size.cy;
        memset(bits, 0, count * sizeof(uint32_t));
        SetBkMode(dc, TRANSPARENT);
        SetTextColor(dc, RGB(255, 255, 255));
        if (draw_line(dc, options.title, 24, 30) &&
            draw_line(dc, options.subtitle, 16, 55) && GdiFlush()) {
            colorize(bits, count, options.text_color);
            BLENDFUNCTION blend = {AC_SRC_OVER, 0, channel(options.text_color.a), AC_SRC_ALPHA};
            POINT origin = {0};
            ok = UpdateLayeredWindow(hwnd, NULL, &position, &size, dc, &origin, 0, &blend, ULW_ALPHA);
        }
        SelectObject(dc, previous);
    }
    if (bitmap)
        DeleteObject(bitmap);
    DeleteDC(dc);
    return ok;
}
