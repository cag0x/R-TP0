/// @file
/// Implementation of rty/app/screenshot.h.
/// @ingroup app
#include "rty/app/screenshot.h"
#include <objidl.h>  // gdiplus.h needs IStream, which WIN32_LEAN_AND_MEAN leaves out
#include <gdiplus.h>
#include <dwmapi.h>

namespace rty {

/// GDI+'s PNG encoder.
static const CLSID PNG_ENCODER = {0x557cf406, 0x1a04, 0x11d3, {0x9a, 0x73, 0x00, 0x00, 0xf8, 0x1e, 0xf3, 0x2e}};

bool save_dib_png(HBITMAP dib, const std::wstring& path) {
    DIBSECTION ds;
    if (GetObjectW(dib, sizeof ds, &ds) != sizeof ds || ds.dsBm.bmBitsPixel != 32) return false;
    ULONG_PTR token;
    Gdiplus::GdiplusStartupInput input;
    if (Gdiplus::GdiplusStartup(&token, &input, nullptr) != Gdiplus::Ok) return false;
    bool ok;
    {
        Gdiplus::Bitmap image(ds.dsBm.bmWidth, ds.dsBm.bmHeight, ds.dsBm.bmWidthBytes, PixelFormat32bppPARGB,
                              (BYTE*)ds.dsBm.bmBits);
        ok = image.Save(path.c_str(), &PNG_ENCODER, nullptr) == Gdiplus::Ok;
    }
    Gdiplus::GdiplusShutdown(token);
    return ok;
}

bool save_screenshot(HWND hwnd, const std::wstring& path) {
    // Paint what's pending first: PrintWindow catches a child that hasn't repainted yet (after a focus change) as
    // grey bars, which the screen never shows.
    RedrawWindow(hwnd, nullptr, nullptr, RDW_UPDATENOW | RDW_ALLCHILDREN);
    DwmFlush();
    RECT r;
    GetWindowRect(hwnd, &r);
    HDC screen = GetDC(nullptr);
    HDC mem = CreateCompatibleDC(screen);
    HBITMAP bmp = CreateCompatibleBitmap(screen, r.right - r.left, r.bottom - r.top);
    HGDIOBJ old = SelectObject(mem, bmp);
    bool ok = PrintWindow(hwnd, mem, PW_RENDERFULLCONTENT);
    SelectObject(mem, old);

    ULONG_PTR token;
    Gdiplus::GdiplusStartupInput input;
    if (ok && Gdiplus::GdiplusStartup(&token, &input, nullptr) == Gdiplus::Ok) {
        {
            Gdiplus::Bitmap image(bmp, nullptr);  // destroyed before GDI+ shuts down
            ok = image.Save(path.c_str(), &PNG_ENCODER, nullptr) == Gdiplus::Ok;
        }
        Gdiplus::GdiplusShutdown(token);
    } else {
        ok = false;
    }
    DeleteObject(bmp);
    DeleteDC(mem);
    ReleaseDC(nullptr, screen);
    return ok;
}

}  // namespace rty
