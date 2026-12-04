/* wing32.c - stand-in for Microsoft WinG 1.0 (WING32.DLL) on modern Windows.
 *
 * Krypton Egg's Win32 build (WKE32.EXE) imports six WinG functions. WinG's own DLL refuses to run outside the
 * Windows system directory; this replacement implements the same six calls on GDI DIB sections, which modern
 * Windows converts to the desktop's true-colour format itself. Load it by placing it next to WKE32.EXE.
 */
#include <windows.h>

/* WinGCreateDC: a memory DC for WinG bitmaps. */
HDC WINAPI WinGCreateDC(void)
{
    return CreateCompatibleDC(NULL);
}

/* WinGRecommendDIBFormat: WinG's fastest format is an 8-bit, top-down DIB (negative height). */
BOOL WINAPI WinGRecommendDIBFormat(BITMAPINFO *info)
{
    if (!info)
        return FALSE;
    info->bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    info->bmiHeader.biWidth = 1;
    info->bmiHeader.biHeight = -1;
    info->bmiHeader.biPlanes = 1;
    info->bmiHeader.biBitCount = 8;
    info->bmiHeader.biCompression = BI_RGB;
    info->bmiHeader.biSizeImage = 0;
    info->bmiHeader.biXPelsPerMeter = 0;
    info->bmiHeader.biYPelsPerMeter = 0;
    info->bmiHeader.biClrUsed = 0;
    info->bmiHeader.biClrImportant = 0;
    return TRUE;
}

/* WinGCreateBitmap: a DIB section with the caller's header and colour table; *bits receives the pixel memory. */
HBITMAP WINAPI WinGCreateBitmap(HDC dc, const BITMAPINFO *info, void **bits)
{
    void *pixels = NULL;
    HBITMAP bitmap = CreateDIBSection(dc, info, DIB_RGB_COLORS, &pixels, NULL, 0);
    if (bits)
        *bits = bitmap ? pixels : NULL;
    return bitmap;
}

/* WinGSetDIBColorTable: palette entries of the bitmap selected into the WinG DC. */
UINT WINAPI WinGSetDIBColorTable(HDC dc, UINT start, UINT count, const RGBQUAD *colors)
{
    return SetDIBColorTable(dc, start, count, colors);
}

BOOL WINAPI WinGBitBlt(HDC dst, int x, int y, int width, int height, HDC src, int src_x, int src_y)
{
    return BitBlt(dst, x, y, width, height, src, src_x, src_y, SRCCOPY);
}

BOOL WINAPI WinGStretchBlt(HDC dst, int x, int y, int width, int height, HDC src, int src_x, int src_y,
                           int src_width, int src_height)
{
    int old = SetStretchBltMode(dst, COLORONCOLOR);
    BOOL ok = StretchBlt(dst, x, y, width, height, src, src_x, src_y, src_width, src_height, SRCCOPY);
    SetStretchBltMode(dst, old);
    return ok;
}
