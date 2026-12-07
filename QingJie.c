// 轻截 Lite — 纯 Win32 截图标注工具（无运行时依赖）
// 编译: zig cc -target x86_64-windows-gnu -municode -Os -s -Wl,--subsystem,windows
#define UNICODE
#define _UNICODE
#include <windows.h>
#include <windowsx.h>
#include <shellapi.h>
#include <shlobj.h>
#include <tlhelp32.h>
#include <commdlg.h>
#include <wchar.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <stdio.h>
#include <stdarg.h>

#define APP_NAME   L"轻截 Lite"
#define WM_TRAY    (WM_APP + 1)
#define ID_HOTKEY  1
#define ID_EDIT    100

// ---------------- GDI+ 最小绑定 ----------------
typedef int (WINAPI *P_Startup)(ULONG_PTR*, const void*, void**);
typedef int (WINAPI *P_CreateFromHDC)(HDC, void**);
typedef int (WINAPI *P_DeleteGraphics)(void*);
typedef int (WINAPI *P_SetSmoothing)(void*, int);
typedef int (WINAPI *P_SetPixelOffset)(void*, int);
typedef int (WINAPI *P_CreateSolidFill)(DWORD, void**);
typedef int (WINAPI *P_DeleteBrush)(void*);
typedef int (WINAPI *P_CreatePen1)(DWORD, float, int, void**);
typedef int (WINAPI *P_DeletePen)(void*);
typedef int (WINAPI *P_DrawLine)(void*, void*, float, float, float, float);
typedef int (WINAPI *P_DrawRect)(void*, void*, float, float, float, float);
typedef int (WINAPI *P_DrawEllipse)(void*, void*, float, float, float, float);
typedef int (WINAPI *P_FillRect)(void*, void*, float, float, float, float);
typedef int (WINAPI *P_FillEllipse)(void*, void*, float, float, float, float);
typedef int (WINAPI *P_FillPolygon)(void*, void*, void*, int, int);
typedef int (WINAPI *P_DrawImageRectI)(void*, void*, int, int, int, int);
typedef int (WINAPI *P_CreateBmpFromHBITMAP)(HBITMAP, HPALETTE, void**);
typedef int (WINAPI *P_DisposeImage)(void*);
typedef int (WINAPI *P_SaveImageToFile)(void*, const WCHAR*, const CLSID*, const void*);
typedef int (WINAPI *P_GetEncodersSize)(UINT*, UINT*);
typedef int (WINAPI *P_GetEncoders)(UINT, UINT, void*);
typedef int (WINAPI *P_CreatePath)(int, void**);
typedef int (WINAPI *P_AddPathArc)(void*, float, float, float, float, float, float);
typedef int (WINAPI *P_ClosePathFigure)(void*);
typedef int (WINAPI *P_FillPath)(void*, void*, void*);
typedef int (WINAPI *P_DeletePath)(void*);
typedef int (WINAPI *P_SetTextRendering)(void*, int);
typedef int (WINAPI *P_CreateFontFamily)(const WCHAR*, const void*, void**);
typedef int (WINAPI *P_CreateFont)(void*, float, int, int, void**);
typedef int (WINAPI *P_DeleteFont)(void*);
typedef int (WINAPI *P_CreateStringFormat)(int, WORD, void**);
typedef int (WINAPI *P_SetStringAlign)(void*, int);
typedef int (WINAPI *P_SetStringLineAlign)(void*, int);
typedef int (WINAPI *P_DrawString)(void*, const WCHAR*, int, void*, void*, void*, void*);

static P_Startup              pStartup;
static P_CreateFromHDC        pCreateFromHDC;
static P_DeleteGraphics       pDeleteGraphics;
static P_SetSmoothing         pSetSmoothing;
static P_SetPixelOffset       pSetPixelOffset;
static P_CreateSolidFill      pCreateSolidFill;
static P_DeleteBrush          pDeleteBrush;
static P_CreatePen1           pCreatePen1;
static P_DeletePen            pDeletePen;
static P_DrawLine             pDrawLine;
static P_DrawRect             pDrawRect;
static P_DrawEllipse          pDrawEllipse;
static P_FillRect             pFillRect;
static P_FillEllipse          pFillEllipse;
static P_FillPolygon          pFillPolygon;
static P_DrawImageRectI       pDrawImageRectI;
static P_CreateBmpFromHBITMAP pCreateBmpFromHBITMAP;
static P_DisposeImage         pDisposeImage;
static P_SaveImageToFile      pSaveImageToFile;
static P_GetEncodersSize      pGetEncodersSize;
static P_GetEncoders          pGetEncoders;
static P_CreatePath           pCreatePath;
static P_AddPathArc           pAddPathArc;
static P_ClosePathFigure      pClosePathFigure;
static P_FillPath             pFillPath;
static P_DeletePath           pDeletePath;
static P_SetTextRendering     pSetTextRendering;
typedef int (WINAPI *P_SetPenDash)(void*, int);
static P_SetPenDash           pSetPenDash;
static P_CreateFontFamily     pCreateFontFamily;
static P_CreateFont           pCreateFont;
static P_DeleteFont           pDeleteFont;
static P_CreateStringFormat   pCreateStringFormat;
static P_SetStringAlign       pSetStringAlign;
static P_SetStringLineAlign   pSetStringLineAlign;
static P_DrawString           pDrawString;

static ULONG_PTR g_gdipToken = 0;

// PNG 编码器 CLSID（GDI+ 固定值，避免枚举编码器）
static const CLSID CLSID_PNG = { 0x557CF406, 0x1A04, 0x11D3,
                                 { 0x9A, 0x73, 0x00, 0x00, 0xF8, 0x1E, 0xF3, 0x2E } };

static void* G(HMODULE h, const char* n) { return (void*)GetProcAddress(h, n); }

static BOOL load_gdiplus(void) {
    HMODULE h = LoadLibraryW(L"gdiplus.dll");
    if (!h) return FALSE;
    pStartup              = (P_Startup)G(h, "GdiplusStartup");
    pCreateFromHDC        = (P_CreateFromHDC)G(h, "GdipCreateFromHDC");
    pDeleteGraphics       = (P_DeleteGraphics)G(h, "GdipDeleteGraphics");
    pSetSmoothing         = (P_SetSmoothing)G(h, "GdipSetSmoothingMode");
    pSetPixelOffset       = (P_SetPixelOffset)G(h, "GdipSetPixelOffsetMode");
    pCreateSolidFill      = (P_CreateSolidFill)G(h, "GdipCreateSolidFill");
    pDeleteBrush          = (P_DeleteBrush)G(h, "GdipDeleteBrush");
    pCreatePen1           = (P_CreatePen1)G(h, "GdipCreatePen1");
    pDeletePen           = (P_DeletePen)G(h, "GdipDeletePen");
    pDrawLine             = (P_DrawLine)G(h, "GdipDrawLine");
    pDrawRect             = (P_DrawRect)G(h, "GdipDrawRectangle");
    pDrawEllipse          = (P_DrawEllipse)G(h, "GdipDrawEllipse");
    pFillRect             = (P_FillRect)G(h, "GdipFillRectangle");
    pFillEllipse          = (P_FillEllipse)G(h, "GdipFillEllipse");
    pFillPolygon          = (P_FillPolygon)G(h, "GdipFillPolygon");
    pDrawImageRectI       = (P_DrawImageRectI)G(h, "GdipDrawImageRectI");
    pCreateBmpFromHBITMAP = (P_CreateBmpFromHBITMAP)G(h, "GdipCreateBitmapFromHBITMAP");
    pDisposeImage         = (P_DisposeImage)G(h, "GdipDisposeImage");
    pSaveImageToFile      = (P_SaveImageToFile)G(h, "GdipSaveImageToFile");
    pGetEncodersSize      = (P_GetEncodersSize)G(h, "GdipGetImageEncodersSize");
    pGetEncoders          = (P_GetEncoders)G(h, "GdipGetImageEncoders");
    pCreatePath           = (P_CreatePath)G(h, "GdipCreatePath");
    pAddPathArc           = (P_AddPathArc)G(h, "GdipAddPathArc");
    pClosePathFigure      = (P_ClosePathFigure)G(h, "GdipClosePathFigure");
    pFillPath             = (P_FillPath)G(h, "GdipFillPath");
    pDeletePath           = (P_DeletePath)G(h, "GdipDeletePath");
    pSetTextRendering     = (P_SetTextRendering)G(h, "GdipSetTextRenderingHint");
    pSetPenDash           = (P_SetPenDash)G(h, "GdipSetPenDashStyle");
    pCreateFontFamily     = (P_CreateFontFamily)G(h, "GdipCreateFontFamilyFromName");
    pCreateFont           = (P_CreateFont)G(h, "GdipCreateFont");
    pDeleteFont           = (P_DeleteFont)G(h, "GdipDeleteFont");
    pCreateStringFormat   = (P_CreateStringFormat)G(h, "GdipCreateStringFormat");
    pSetStringAlign       = (P_SetStringAlign)G(h, "GdipSetStringFormatAlign");
    pSetStringLineAlign   = (P_SetStringLineAlign)G(h, "GdipSetStringFormatLineAlign");
    pDrawString           = (P_DrawString)G(h, "GdipDrawString");

    typedef struct { UINT32 v; void* cb; BOOL t1; BOOL t2; } GPIn;
    GPIn in = { 1, 0, FALSE, FALSE };
    void* out = 0;
    if (!pStartup || !pDrawString) return FALSE;
    return pStartup(&g_gdipToken, &in, &out) == 0;
}

// ---------------- 状态 ----------------
enum { A_RECT = 1, A_ELLIPSE, A_ARROW, A_PEN, A_MOSAIC, A_TEXT };
enum { T_NONE = 0, T_RECT, T_ELLIPSE, T_ARROW, T_PEN, T_MOSAIC, T_TEXT };

#define MAX_ANNOT 200
#define MAX_PTS   512

typedef struct {
    int type;
    RECT r;
    POINT p1, p2;
    POINT pts[MAX_PTS];
    int npts;
    DWORD color;
    int w;
    HBITMAP mosaic;
    WCHAR text[200];
    POINT tpos;
} Annot;

static HWND   g_hwnd;
static HINSTANCE g_inst;

static HBITMAP g_shot, g_dim;
static void*   g_shotBits;      // 原图像素，马赛克取样用
static HBITMAP g_mosBmp;        // 马赛克图层（选区大小）
static HDC     g_mosDC;
static void*   g_mosBits;
static int     g_mosW, g_mosH;
static BOOL    g_mosUsed;
static RECT    g_mosDirty;
static int     g_mosBlock = 14;   // 马赛克块大小
static int     g_mosRadius = 24;  // 笔刷半径
static HDC     g_shotDC, g_dimDC;
static int     g_w, g_h, g_vx, g_vy;

static RECT    g_sel;
static BOOL    g_hasSel;
static int     g_mode;          // 0 none 1 new 2 move 3 resize
static POINT   g_dragFrom, g_moveLast;
static int     g_resizeDir;     // bit: 1 left 2 right 4 top 8 bottom
static int     g_tool;
static int     g_nAnnot;
static Annot   g_annot[MAX_ANNOT];
static Annot   g_temp;
static BOOL    g_drawing;
static DWORD   g_color = 0xFFE8453C;
static int     g_penW;
static HWND    g_edit;
static WNDPROC g_editPrev;
static HBRUSH  g_editBrush;
static POINT   g_textPos;
static POINT   g_hover;
static BOOL    g_tracking;
static RECT    g_lastSel;
static BOOL    g_hasLast;
static int     g_selAnnot = -1;      // 当前选中的标注，-1 为无
static int     g_colorIdx = 0;
static const DWORD COLORS[6] = {
    0xFFE8453C, 0xFFF5A623, 0xFF07C160, 0xFF2B8EF0, 0xFF101010, 0xFFFFFFFF
};
static int     g_hintAlpha;
static UINT_PTR g_hintTimer;
static int     g_hotkeyOK;
static BOOL    g_daemon = TRUE;
static HICON   g_icon;

static BOOL g_btnHover = -1;

// ---------------- 配置 / 热键 ----------------
#define MOD_ALT     0x0001
#define MOD_CONTROL 0x0002
#define MOD_SHIFT   0x0004

static const struct { int mods; UINT vk; const WCHAR* name; } HOTKEYS[] = {
    { 0, (UINT)VK_F1, L"F1" },
    { 0, (UINT)VK_F2, L"F2" },
    { MOD_ALT, (UINT)'A', L"Alt+A" },
    { MOD_CONTROL | MOD_ALT, (UINT)'S', L"Ctrl+Alt+S" },
    { MOD_CONTROL | MOD_ALT, (UINT)'A', L"Ctrl+Alt+A" },
    { 0, (UINT)VK_SNAPSHOT, L"PrintScreen" },
};
#define HOTKEY_COUNT ((int)(sizeof(HOTKEYS) / sizeof(HOTKEYS[0])))

static WCHAR g_iniPath[MAX_PATH];
static int   g_hotkeyIdx = 0;
static int   g_autostart = 0;
static int   g_startCap  = 0;
static int   g_hotkeyRegistered = 0;
static int   g_effHotkey = 0;         // 实际生效的热键下标
static BOOL  g_hotkeyShifted = FALSE; // 是否因微信而让位
static BOOL  g_wechatWas = FALSE;
static UINT_PTR g_watchTimer = 0;
#define HK_ALT_A      2               // HOTKEYS[2] == Alt+A
#define HK_CTRL_ALT_A 4               // HOTKEYS[4] == Ctrl+Alt+A
static HWND  g_setWnd;
static HWND  g_cbHotkey, g_chkAuto, g_chkStart;
static HFONT g_uiFont;
static int   g_uiScale = 1;

#define IDC_HOTKEY 2001
#define IDC_AUTO   2002
#define IDC_START  2003
#define IDC_OK     2004
#define IDC_CANCEL 2005
#define RUN_KEY    L"Software\\Microsoft\\Windows\\CurrentVersion\\Run"
static RECT g_barR;
static RECT g_btnR[16];
static int  g_btnCount;

// ---------------- 小工具 ----------------
static int clamp(int v, int a, int b) { return v < a ? a : (v > b ? b : v); }

static DWORD argb(BYTE a, BYTE r, BYTE g, BYTE b) {
    return ((DWORD)a << 24) | ((DWORD)r << 16) | ((DWORD)g << 8) | b;
}

static void fill_round(void* g, void* br, float x, float y, float w, float h, float r) {
    if (w <= 0 || h <= 0) return;
    void* path = 0;
    float d = r * 2;
    pCreatePath(0, &path);
    pAddPathArc(path, x, y, d, d, 180, 90);
    pAddPathArc(path, x + w - d, y, d, d, 270, 90);
    pAddPathArc(path, x + w - d, y + h - d, d, d, 0, 90);
    pAddPathArc(path, x, y + h - d, d, d, 90, 90);
    pClosePathFigure(path);
    pFillPath(g, br, path);
    pDeletePath(path);
}

static void draw_text(void* g, const WCHAR* s, float x, float y, float size, DWORD color, BOOL bold) {
    static void* fam = 0;
    if (!fam) pCreateFontFamily(L"Microsoft YaHei", 0, &fam);
    if (!fam) return;
    void* font = 0;
    pCreateFont(fam, size, bold ? 1 : 0, 2 /*UnitPixel*/, &font);
    if (!font) return;
    void* fmt = 0;
    pCreateStringFormat(0, 0, &fmt);
    pSetStringAlign(fmt, 0);
    pSetStringLineAlign(fmt, 0);
    void* br = 0;
    pCreateSolidFill(color, &br);
    typedef struct { float X, Y, W, H; } RF;
    RF rc = { x, y, 4000.0f, 2000.0f };
    pDrawString(g, s, -1, font, &rc, fmt, br);
    pDeleteBrush(br);
    pDeleteFont(font);
}

static int text_width(const WCHAR* s, int px) {
    HDC dc = GetDC(0);
    HGDIOBJ old = SelectObject(dc, GetStockObject(DEFAULT_GUI_FONT));
    SIZE sz = { 0, 0 };
    GetTextExtentPoint32W(dc, s, (int)wcslen(s), &sz);
    SelectObject(dc, old);
    ReleaseDC(0, dc);
    return sz.cx * px / 12;
}

// ---------------- 截屏 ----------------
static void free_mosaic(void) {
    if (g_mosDC)  { DeleteDC(g_mosDC); g_mosDC = 0; }
    if (g_mosBmp) { DeleteObject(g_mosBmp); g_mosBmp = 0; }
    g_mosBits = 0; g_mosW = g_mosH = 0; g_mosUsed = FALSE;
    SetRectEmpty(&g_mosDirty);
}

static void free_surfaces(void) {
    free_mosaic();
    if (g_shotDC) { DeleteDC(g_shotDC); g_shotDC = 0; }
    if (g_dimDC)  { DeleteDC(g_dimDC);  g_dimDC = 0; }
    if (g_shot)   { DeleteObject(g_shot); g_shot = 0; g_shotBits = 0; }
    if (g_dim)    { DeleteObject(g_dim); g_dim = 0; }
}

static HBITMAP make_dib(HDC* outDC, int w, int h, void** bits) {
    HDC screen = GetDC(0);
    HDC dc = CreateCompatibleDC(screen);
    ReleaseDC(0, screen);
    BITMAPINFO bi;
    ZeroMemory(&bi, sizeof(bi));
    bi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    bi.bmiHeader.biWidth = w;
    bi.bmiHeader.biHeight = -h;
    bi.bmiHeader.biPlanes = 1;
    bi.bmiHeader.biBitCount = 32;
    bi.bmiHeader.biCompression = BI_RGB;
    void* px = 0;
    HBITMAP bm = CreateDIBSection(dc, &bi, DIB_RGB_COLORS, &px, 0, 0);
    SelectObject(dc, bm);
    if (outDC) *outDC = dc; else DeleteDC(dc);
    if (bits) *bits = px;
    return bm;
}

static BOOL grab_screen(void) {
    free_surfaces();
    g_vx = GetSystemMetrics(SM_XVIRTUALSCREEN);
    g_vy = GetSystemMetrics(SM_YVIRTUALSCREEN);
    g_w  = GetSystemMetrics(SM_CXVIRTUALSCREEN);
    g_h  = GetSystemMetrics(SM_CYVIRTUALSCREEN);
    if (g_w <= 0 || g_h <= 0) return FALSE;

    void* px = 0;
    g_shot = make_dib(&g_shotDC, g_w, g_h, &px);
    g_shotBits = px;
    if (!g_shot) return FALSE;

    HDC screen = GetDC(0);
    BitBlt(g_shotDC, 0, 0, g_w, g_h, screen, g_vx, g_vy, SRCCOPY | CAPTUREBLT);
    ReleaseDC(0, screen);

    // 预合成暗化底图，拖动时只做两次贴图
    void* dp = 0;
    g_dim = make_dib(&g_dimDC, g_w, g_h, &dp);
    if (!g_dim) return FALSE;
    DWORD* s = (DWORD*)px;
    DWORD* d = (DWORD*)dp;
    int n = g_w * g_h;
    for (int i = 0; i < n; i++) {
        DWORD c = s[i];
        BYTE b = (BYTE)((c & 0xFF) * 128 / 255);
        BYTE g2 = (BYTE)(((c >> 8) & 0xFF) * 128 / 255);
        BYTE r = (BYTE)(((c >> 16) & 0xFF) * 128 / 255);
        d[i] = ((DWORD)r << 16) | ((DWORD)g2 << 8) | b;
    }
    return TRUE;
}

// ---------------- 标注绘制 ----------------
static void draw_arrow(void* g, float x1, float y1, float x2, float y2, DWORD col, float w) {
    void* pen = 0;
    pCreatePen1(col, w, 2, &pen);
    pDrawLine(g, pen, x1, y1, x2, y2);
    pDeletePen(pen);
    float ang = (float)atan2(y2 - y1, x2 - x1);
    float len = 10.0f + w * 2.2f;
    float sp = 0.42f;
    typedef struct { float X, Y; } PF;
    PF tri[3];
    tri[0].X = x2; tri[0].Y = y2;
    tri[1].X = x2 - len * (float)cos(ang - sp); tri[1].Y = y2 - len * (float)sin(ang - sp);
    tri[2].X = x2 - len * (float)cos(ang + sp); tri[2].Y = y2 - len * (float)sin(ang + sp);
    void* br = 0;
    pCreateSolidFill(col, &br);
    pFillPolygon(g, br, tri, 3, 0);
    pDeleteBrush(br);
}

static void draw_annot(void* g, Annot* a) {
    switch (a->type) {
    case A_RECT: {
        void* pen = 0;
        pCreatePen1(a->color, (float)a->w, 2, &pen);
        pDrawRect(g, pen, (float)a->r.left, (float)a->r.top,
                  (float)(a->r.right - a->r.left), (float)(a->r.bottom - a->r.top));
        pDeletePen(pen);
        break;
    }
    case A_ELLIPSE: {
        void* pen = 0;
        pCreatePen1(a->color, (float)a->w, 2, &pen);
        pDrawEllipse(g, pen, (float)a->r.left, (float)a->r.top,
                     (float)(a->r.right - a->r.left), (float)(a->r.bottom - a->r.top));
        pDeletePen(pen);
        break;
    }
    case A_ARROW:
        draw_arrow(g, (float)a->p1.x, (float)a->p1.y, (float)a->p2.x, (float)a->p2.y, a->color, (float)a->w);
        break;
    case A_PEN: {
        if (a->npts < 2) break;
        void* pen = 0;
        pCreatePen1(a->color, (float)a->w, 2, &pen);
        for (int i = 1; i < a->npts; i++)
            pDrawLine(g, pen, (float)a->pts[i - 1].x, (float)a->pts[i - 1].y,
                      (float)a->pts[i].x, (float)a->pts[i].y);
        pDeletePen(pen);
        break;
    }
    case A_MOSAIC: {
        if (!a->mosaic) break;
        void* bmp = 0;
        if (pCreateBmpFromHBITMAP(a->mosaic, 0, &bmp) == 0 && bmp) {
            pDrawImageRectI(g, bmp, a->r.left, a->r.top,
                            a->r.right - a->r.left, a->r.bottom - a->r.top);
            pDisposeImage(bmp);
        }
        break;
    }
    case A_TEXT: {
        draw_text(g, a->text, (float)a->tpos.x, (float)a->tpos.y - 20.0f, 20.0f, a->color, TRUE);
        break;
    }
    }
}

// ---------------- 马赛克生成 ----------------

// ---------------- 马赛克笔刷（抹哪打哪，和微信一致） ----------------
static BOOL ensure_mosaic(void) {
    int w = g_sel.right - g_sel.left;
    int h = g_sel.bottom - g_sel.top;
    if (w <= 0 || h <= 0) return FALSE;
    if (g_mosBmp && g_mosW == w && g_mosH == h) return TRUE;
    free_mosaic();
    g_mosBmp = make_dib(&g_mosDC, w, h, &g_mosBits);
    if (!g_mosBmp) return FALSE;
    g_mosW = w; g_mosH = h;
    // 先用原画面填满图层，未涂抹区域才能和背景无缝衔接
    BitBlt(g_mosDC, 0, 0, w, h, g_shotDC, g_sel.left, g_sel.top, SRCCOPY);
    return TRUE;
}

static void mosaic_dab(int x, int y) {
    if (!g_hasSel || !g_shotBits) return;
    if (!ensure_mosaic()) return;

    int lx = x - g_sel.left;
    int ly = y - g_sel.top;
    int R = g_mosRadius, B = g_mosBlock;

    int bx0 = ((lx - R) / B) * B, by0 = ((ly - R) / B) * B;
    int bx1 = ((lx + R) / B + 1) * B, by1 = ((ly + R) / B + 1) * B;
    if (bx0 < 0) bx0 = 0;
    if (by0 < 0) by0 = 0;
    if (bx1 > g_mosW) bx1 = g_mosW;
    if (by1 > g_mosH) by1 = g_mosH;
    if (bx1 <= bx0 || by1 <= by0) return;

    DWORD* dst = (DWORD*)g_mosBits;
    DWORD* src = (DWORD*)g_shotBits;
    int sw = g_w;
    int R2 = R * R;

    for (int by = by0; by < by1; by += B) {
        int ey = by + B; if (ey > g_mosH) ey = g_mosH;
        for (int bx = bx0; bx < bx1; bx += B) {
            int cx = bx + B / 2 - lx, cy = by + B / 2 - ly;
            if (cx * cx + cy * cy > R2) continue;
            int ex = bx + B; if (ex > g_mosW) ex = g_mosW;

            long sb = 0, sg = 0, sr = 0, n = 0;
            for (int yy = by; yy < ey; yy++) {
                int sy = g_sel.top + yy;
                if (sy < 0 || sy >= g_h) continue;
                DWORD* row = src + (long)sy * sw + (g_sel.left + bx);
                for (int xx = bx; xx < ex; xx++) {
                    DWORD c = row[xx - bx];
                    sb += c & 0xFF; sg += (c >> 8) & 0xFF; sr += (c >> 16) & 0xFF; n++;
                }
            }
            if (!n) continue;
            DWORD avg = ((DWORD)(sr / n) << 16) | ((DWORD)(sg / n) << 8) | (DWORD)(sb / n);
            for (int yy = by; yy < ey; yy++) {
                DWORD* row = dst + (long)yy * g_mosW;
                for (int xx = bx; xx < ex; xx++) row[xx] = avg;
            }
        }
    }

    if (g_mosUsed) {
        RECT r = { bx0, by0, bx1, by1 };
        RECT d;
        UnionRect(&d, &g_mosDirty, &r);
        g_mosDirty = d;
    } else {
        SetRect(&g_mosDirty, bx0, by0, bx1, by1);
        g_mosUsed = TRUE;
    }
}

static HBITMAP bake_mosaic(RECT r, int block) {
    int w = r.right - r.left, h = r.bottom - r.top;
    if (w < 4 || h < 4) return 0;
    void* dx = 0;
    HBITMAP bm = make_dib(0, w, h, &dx);
    if (!bm) return 0;
    HDC mdc = CreateCompatibleDC(0);
    HGDIOBJ old = SelectObject(mdc, bm);
    HDC sdc = g_shotDC;
    StretchBlt(mdc, 0, 0, w, h, sdc, r.left, r.top, w, h, SRCCOPY);
    SelectObject(mdc, old);
    DeleteDC(mdc);

    DWORD* p = (DWORD*)dx;
    int bw = (w + block - 1) / block;
    int bh = (h + block - 1) / block;
    for (int by = 0; by < bh; by++) {
        for (int bx = 0; bx < bw; bx++) {
            int x0 = bx * block, y0 = by * block;
            int x1 = x0 + block, y1 = y0 + block;
            if (x1 > w) x1 = w;
            if (y1 > h) y1 = h;
            long sumB = 0, sumG = 0, sumR = 0, cnt = 0;
            for (int y = y0; y < y1; y++) {
                DWORD* row = p + (long)y * w;
                for (int x = x0; x < x1; x++) {
                    DWORD c = row[x];
                    sumB += c & 0xFF; sumG += (c >> 8) & 0xFF; sumR += (c >> 16) & 0xFF;
                    cnt++;
                }
            }
            if (!cnt) cnt = 1;
            DWORD avg = ((DWORD)(sumR / cnt) << 16) | ((DWORD)(sumG / cnt) << 8) | (DWORD)(sumB / cnt);
            for (int y = y0; y < y1; y++) {
                DWORD* row = p + (long)y * w;
                for (int x = x0; x < x1; x++) row[x] = avg;
            }
        }
    }
    return bm;
}

// ---------------- 工具栏布局 ----------------
static void layout_bar(void) {
    g_btnCount = 0;
    // g_btnR 容量 16，下面最多填 11 个
    const int BW = 34, BH = 32, PAD = 6, GAP = 0;
    int x = PAD;
    for (int i = 0; i < 7; i++) {
        g_btnR[g_btnCount].left = x;
        g_btnR[g_btnCount].top = 5;
        g_btnR[g_btnCount].right = x + BW;
        g_btnR[g_btnCount].bottom = 5 + BH;
        g_btnCount++;
        x += BW + GAP;
    }
    x += 5;
    g_btnR[g_btnCount].left = x; g_btnR[g_btnCount].top = 5;
    g_btnR[g_btnCount].right = x + BW; g_btnR[g_btnCount].bottom = 5 + BH;
    g_btnCount++;
    x += BW;
    for (int i = 0; i < 3; i++) {
        g_btnR[g_btnCount].left = x; g_btnR[g_btnCount].top = 5;
        g_btnR[g_btnCount].right = x + BW; g_btnR[g_btnCount].bottom = 5 + BH;
        g_btnCount++;
        x += BW;
    }
    g_barR.left = 0; g_barR.top = 0;
    g_barR.right = x + PAD; g_barR.bottom = 5 + BH + 5;
}

static void place_bar(void) {
    layout_bar();
    int bw = g_barR.right, bh = g_barR.bottom;
    int x = (g_sel.left + g_sel.right) / 2 - bw / 2;
    int y = g_sel.bottom + 10;
    if (y + bh > g_h - 6) y = g_sel.top - bh - 10;
    x = clamp(x, 6, g_w - bw - 6);
    y = clamp(y, 6, g_h - bh - 6);
    OffsetRect(&g_barR, x - g_barR.left, y - g_barR.top);
    for (int i = 0; i < g_btnCount; i++)
        OffsetRect(&g_btnR[i], x, y);
}

// ---------------- 图标 ----------------
static void icon_select(void* g, float cx, float cy, DWORD c) {
    typedef struct { float X, Y; } PF;
    PF tri[3] = { { cx - 4.5f, cy - 9 }, { cx - 4.5f, cy + 5 }, { cx + 5.5f, cy - 2 } };
    void* br = 0;
    pCreateSolidFill(c, &br);
    pFillPolygon(g, br, tri, 3, 0);
    pDeleteBrush(br);
    void* pen = 0;
    pCreatePen1(c, 2.0f, 2, &pen);
    pDrawLine(g, pen, cx + 1.5f, cy + 1.0f, cx + 5.0f, cy + 8.0f);
    pDeletePen(pen);
}

static void icon_rect(void* g, float cx, float cy, DWORD c) {
    void* pen = 0; pCreatePen1(c, 1.6f, 2, &pen);
    pDrawRect(g, pen, cx - 7, cy - 5.5f, 14, 11);
    pDeletePen(pen);
}
static void icon_ellipse(void* g, float cx, float cy, DWORD c) {
    void* pen = 0; pCreatePen1(c, 1.6f, 2, &pen);
    pDrawEllipse(g, pen, cx - 7, cy - 5.5f, 14, 11);
    pDeletePen(pen);
}
static void icon_arrow(void* g, float cx, float cy, DWORD c) {
    draw_arrow(g, cx - 7, cy + 6, cx + 6, cy - 6, c, 1.8f);
}
static void icon_pen(void* g, float cx, float cy, DWORD c) {
    void* pen = 0; pCreatePen1(c, 1.7f, 2, &pen);
    pDrawLine(g, pen, cx - 6, cy + 6, cx + 4.5f, cy - 4.5f);
    pDrawLine(g, pen, cx + 4.5f, cy - 4.5f, cx + 6.5f, cy - 6.5f);
    pDeletePen(pen);
}
static void icon_mosaic(void* g, float cx, float cy, DWORD c) {
    void* br = 0; pCreateSolidFill(c, &br);
    float u = 4.2f;
    for (int y = 0; y < 3; y++)
        for (int x = 0; x < 3; x++) {
            if ((x + y) & 1) continue;
            pFillRect(g, br, cx - 6.3f + x * u, cy - 6.3f + y * u, u - 0.9f, u - 0.9f);
        }
    pDeleteBrush(br);
}
static void icon_text(void* g, float cx, float cy, DWORD c) {
    draw_text(g, L"A", cx - 6.0f, cy - 8.0f, 15.0f, c, TRUE);
}
static void icon_undo(void* g, float cx, float cy, DWORD c) {
    void* pen = 0; pCreatePen1(c, 1.8f, 2, &pen);
    pDrawLine(g, pen, cx - 6, cy + 2, cx + 1, cy + 2);
    pDrawLine(g, pen, cx + 1, cy + 2, cx + 5, cy - 2);
    pDrawLine(g, pen, cx + 1, cy + 2, cx + 5, cy + 6);
    pDeletePen(pen);
}
static void icon_copy(void* g, float cx, float cy, DWORD c) {
    void* pen = 0; pCreatePen1(c, 1.6f, 2, &pen);
    pDrawRect(g, pen, cx - 6, cy - 6, 9, 9);
    pDrawRect(g, pen, cx - 1, cy - 1, 8, 8);
    pDeletePen(pen);
}
static void icon_save(void* g, float cx, float cy, DWORD c) {
    void* pen = 0; pCreatePen1(c, 1.7f, 2, &pen);
    pDrawLine(g, pen, cx, cy - 7, cx, cy + 3);
    pDrawLine(g, pen, cx, cy + 3, cx - 4, cy - 1);
    pDrawLine(g, pen, cx, cy + 3, cx + 4, cy - 1);
    pDeletePen(pen);
    void* br = 0; pCreateSolidFill(c, &br);
    pFillRect(g, br, cx - 7, cy + 5, 14, 1.8f);
    pDeleteBrush(br);
}
static void icon_close(void* g, float cx, float cy, DWORD c) {
    void* pen = 0; pCreatePen1(c, 1.9f, 2, &pen);
    pDrawLine(g, pen, cx - 5, cy - 5, cx + 5, cy + 5);
    pDrawLine(g, pen, cx + 5, cy - 5, cx - 5, cy + 5);
    pDeletePen(pen);
}


// ---------------- 标注选中 ----------------
static double dist_seg(int px, int py, int x1, int y1, int x2, int y2) {
    double dx = x2 - x1, dy = y2 - y1;
    double L2 = dx * dx + dy * dy;
    if (L2 < 1.0) {
        double ex = px - x1, ey = py - y1;
        return sqrt(ex * ex + ey * ey);
    }
    double t = ((px - x1) * dx + (py - y1) * dy) / L2;
    if (t < 0) t = 0;
    if (t > 1) t = 1;
    double qx = x1 + t * dx, qy = y1 + t * dy;
    double ex = px - qx, ey = py - qy;
    return sqrt(ex * ex + ey * ey);
}

static RECT annot_bounds(const Annot* a) {
    RECT r;
    switch (a->type) {
    case A_RECT:
    case A_ELLIPSE:
    case A_MOSAIC:
        return a->r;
    case A_ARROW:
        SetRect(&r, min(a->p1.x, a->p2.x), min(a->p1.y, a->p2.y),
                max(a->p1.x, a->p2.x), max(a->p1.y, a->p2.y));
        return r;
    case A_PEN: {
        int x1 = a->pts[0].x, y1 = a->pts[0].y, x2 = x1, y2 = y1;
        for (int i = 1; i < a->npts; i++) {
            if (a->pts[i].x < x1) x1 = a->pts[i].x;
            if (a->pts[i].x > x2) x2 = a->pts[i].x;
            if (a->pts[i].y < y1) y1 = a->pts[i].y;
            if (a->pts[i].y > y2) y2 = a->pts[i].y;
        }
        SetRect(&r, x1, y1, x2, y2);
        return r;
    }
    case A_TEXT: {
        int tw = text_width(a->text, 20);
        SetRect(&r, a->tpos.x, a->tpos.y - 22, a->tpos.x + tw + 4, a->tpos.y + 6);
        return r;
    }
    }
    SetRect(&r, 0, 0, 0, 0);
    return r;
}

static int hit_annot(int x, int y) {
    if (g_nAnnot <= 0) return -1;
    for (int i = g_nAnnot - 1; i >= 0; i--) {   // 后画的在上层，优先命中
        const Annot* a = &g_annot[i];
        int tol = 6 + a->w;
        switch (a->type) {
        case A_RECT:
        case A_ELLIPSE: {
            RECT r = a->r;
            InflateRect(&r, tol, tol);
            if (x >= r.left && x <= r.right && y >= r.top && y <= r.bottom) return i;
            break;
        }
        case A_ARROW:
            if (dist_seg(x, y, a->p1.x, a->p1.y, a->p2.x, a->p2.y) <= tol) return i;
            break;
        case A_PEN:
            for (int k = 1; k < a->npts; k++)
                if (dist_seg(x, y, a->pts[k-1].x, a->pts[k-1].y,
                             a->pts[k].x, a->pts[k].y) <= tol) return i;
            break;
        case A_TEXT: {
            RECT r = annot_bounds(a);
            InflateRect(&r, 3, 3);
            if (x >= r.left && x <= r.right && y >= r.top && y <= r.bottom) return i;
            break;
        }
        }
    }
    return -1;
}

static void delete_selected_annot(void) {
    if (g_selAnnot < 0 || g_selAnnot >= g_nAnnot) return;
    for (int i = g_selAnnot; i < g_nAnnot - 1; i++) g_annot[i] = g_annot[i + 1];
    g_nAnnot--;
    g_selAnnot = -1;
}

// ---------------- 主绘制 ----------------
static void paint(HDC target) {
    HDC mem = CreateCompatibleDC(target);
    HBITMAP bmp = CreateCompatibleBitmap(target, g_w, g_h);
    HGDIOBJ old = SelectObject(mem, bmp);

    BitBlt(mem, 0, 0, g_w, g_h, g_dimDC, 0, 0, SRCCOPY);

    RECT sel = g_sel;
    BOOL has = g_hasSel && (sel.right - sel.left) > 1 && (sel.bottom - sel.top) > 1;
    if (has) {
        BitBlt(mem, sel.left, sel.top, sel.right - sel.left, sel.bottom - sel.top,
               g_shotDC, sel.left, sel.top, SRCCOPY);
        if (g_mosUsed) {
            BitBlt(mem, sel.left + g_mosDirty.left, sel.top + g_mosDirty.top,
                   g_mosDirty.right - g_mosDirty.left, g_mosDirty.bottom - g_mosDirty.top,
                   g_mosDC, g_mosDirty.left, g_mosDirty.top, SRCCOPY);
        }
    }

    void* g = 0;
    pCreateFromHDC(mem, &g);
    if (g) {
        pSetSmoothing(g, 4);      // AntiAlias
        pSetPixelOffset(g, 4);    // Half
        pSetTextRendering(g, 3);  // ClearTypeGridFit

        for (int i = 0; i < g_nAnnot; i++) draw_annot(g, &g_annot[i]);
        if (g_drawing) draw_annot(g, &g_temp);

        // 选中标记：蓝色虚线框 + 四角方块
        if (!g_drawing && g_selAnnot >= 0 && g_selAnnot < g_nAnnot) {
            RECT b = annot_bounds(&g_annot[g_selAnnot]);
            InflateRect(&b, 3, 3);
            void* pen = 0;
            pCreatePen1(argb(240, 43, 142, 240), 1.3f, 2, &pen);
            if (pSetPenDash) pSetPenDash(pen, 2);
            pDrawRect(g, pen, (float)b.left, (float)b.top,
                      (float)(b.right - b.left), (float)(b.bottom - b.top));
            pDeletePen(pen);
            void* br = 0;
            pCreateSolidFill(argb(255, 43, 142, 240), &br);
            pFillRect(g, br, (float)b.left - 3, (float)b.top - 3, 7, 7);
            pFillRect(g, br, (float)b.right - 4, (float)b.top - 3, 7, 7);
            pFillRect(g, br, (float)b.left - 3, (float)b.bottom - 4, 7, 7);
            pFillRect(g, br, (float)b.right - 4, (float)b.bottom - 4, 7, 7);
            pDeleteBrush(br);
        }

        if (has) {
            // 选区细边
            void* pen = 0;
            pCreatePen1(argb(255, 255, 255, 255), 1.0f, 2, &pen);
            pDrawRect(g, pen, (float)sel.left, (float)sel.top,
                      (float)(sel.right - sel.left - 1), (float)(sel.bottom - sel.top - 1));
            pDeletePen(pen);

            // 控制点
            if (g_mode != 4) {
                int cx[8], cy[8];
                int mx = (sel.left + sel.right) / 2, my = (sel.top + sel.bottom) / 2;
                cx[0] = sel.left;  cy[0] = sel.top;
                cx[1] = mx;        cy[1] = sel.top;
                cx[2] = sel.right; cy[2] = sel.top;
                cx[3] = sel.left;  cy[3] = my;
                cx[4] = sel.right; cy[4] = my;
                cx[5] = sel.left;  cy[5] = sel.bottom;
                cx[6] = mx;        cy[6] = sel.bottom;
                cx[7] = sel.right; cy[7] = sel.bottom;
                void* wp = 0; pCreateSolidFill(argb(255, 255, 255, 255), &wp);
                void* bp = 0; pCreateSolidFill(argb(70, 0, 0, 0), &bp);
                for (int i = 0; i < 8; i++) {
                    pFillRect(g, bp, (float)cx[i] - 3.5f, (float)cy[i] - 3.5f, 8, 8);
                    pFillRect(g, wp, (float)cx[i] - 3.0f, (float)cy[i] - 3.0f, 6, 6);
                }
                pDeleteBrush(wp); pDeleteBrush(bp);
            }

            // 尺寸标签
            WCHAR sz[64];
            wsprintfW(sz, L"%d × %d", sel.right - sel.left, sel.bottom - sel.top);
            int tw = text_width(sz, 12) + 26;
            int th = 24;
            int lx = sel.left, ly = sel.top - th - 6;
            if (ly < 2) ly = sel.top + 6;
            lx = clamp(lx, 2, g_w - tw - 2);
            void* lb = 0; pCreateSolidFill(argb(184, 0, 0, 0), &lb);
            fill_round(g, lb, (float)lx, (float)ly, (float)tw, (float)th, 6);
            pDeleteBrush(lb);
            draw_text(g, sz, (float)lx + 13, (float)ly + 4, 13.0f, argb(255, 255, 255, 255), FALSE);

            // 工具栏
            void* tb = 0; pCreateSolidFill(argb(240, 26, 26, 29), &tb);
            fill_round(g, tb, (float)g_barR.left, (float)g_barR.top,
                       (float)(g_barR.right - g_barR.left), (float)(g_barR.bottom - g_barR.top), 9);
            pDeleteBrush(tb);

            for (int i = 0; i < g_btnCount; i++) {
                RECT r = g_btnR[i];
                BOOL on = (i == 0) ? (g_tool == T_NONE)
                                   : ((i >= 1 && i <= 6) && g_tool == i);
                if (on) {
                    void* b = 0; pCreateSolidFill(argb(255, 7, 193, 96), &b);
                    fill_round(g, b, (float)r.left + 2, (float)r.top + 2,
                               (float)(r.right - r.left) - 4, (float)(r.bottom - r.top) - 4, 6);
                    pDeleteBrush(b);
                } else if (i == g_btnHover) {
                    void* b = 0; pCreateSolidFill(argb(34, 255, 255, 255), &b);
                    fill_round(g, b, (float)r.left + 2, (float)r.top + 2,
                               (float)(r.right - r.left) - 4, (float)(r.bottom - r.top) - 4, 6);
                    pDeleteBrush(b);
                }
                float cx = (r.left + r.right) / 2.0f, cy = (r.top + r.bottom) / 2.0f;
                DWORD ic = on ? argb(255, 255, 255, 255) : argb(235, 232, 232, 235);
                if (i == 0) icon_select(g, cx, cy, ic);
                else if (i == 1) icon_rect(g, cx, cy, ic);
                else if (i == 2) icon_ellipse(g, cx, cy, ic);
                else if (i == 3) icon_arrow(g, cx, cy, ic);
                else if (i == 4) icon_pen(g, cx, cy, ic);
                else if (i == 5) icon_mosaic(g, cx, cy, ic);
                else if (i == 6) icon_text(g, cx, cy, ic);
                else if (i == 7) icon_undo(g, cx, cy, ic);
                else if (i == 8) icon_copy(g, cx, cy, ic);
                else if (i == 9) icon_save(g, cx, cy, ic);
                else if (i == 10) icon_close(g, cx, cy, ic);
            }
        }

        // 未框选时的十字辅助线
        if (!has && g_tracking) {
            void* pen = 0;
            pCreatePen1(argb(110, 255, 255, 255), 1.0f, 2, &pen);
            pDrawLine(g, pen, 0, (float)g_hover.y, (float)g_w, (float)g_hover.y);
            pDrawLine(g, pen, (float)g_hover.x, 0, (float)g_hover.x, (float)g_h);
            pDeletePen(pen);
        }

        if (g_hintAlpha > 0) {
            const WCHAR* h = L"拖拽框选 · 1-6 选工具 · 滚轮调粗细 · Enter 复制 · Ctrl+S 保存 · Esc 退出";
            int tw = 760, th = 40;
            int x = (g_w - tw) / 2, y = g_h - th - 60;
            void* b = 0; pCreateSolidFill(argb((BYTE)g_hintAlpha, 0, 0, 0), &b);
            fill_round(g, b, (float)x, (float)y, (float)tw, (float)th, 8);
            pDeleteBrush(b);
            draw_text(g, h, (float)x + 26, (float)y + 10, 16.0f, argb(235, 235, 235, 240), FALSE);
        }

        pDeleteGraphics(g);
    }

    BitBlt(target, 0, 0, g_w, g_h, mem, 0, 0, SRCCOPY);
    SelectObject(mem, old);
    DeleteObject(bmp);
    DeleteDC(mem);
}

// ---------------- 输出 ----------------
static BOOL render_result(HBITMAP* outBmp, HDC* outDC, int* ow, int* oh) {
    RECT r = g_sel;
    int w = r.right - r.left, h = r.bottom - r.top;
    if (w <= 0 || h <= 0) return FALSE;
    void* px = 0;
    HBITMAP bm = make_dib(outDC, w, h, &px);
    if (!bm) return FALSE;

    HDC sdc = 0;
    HBITMAP sb = make_dib(&sdc, w, h, 0);
    BitBlt(sdc, 0, 0, w, h, g_shotDC, r.left, r.top, SRCCOPY);

    if (g_mosUsed) {
        BitBlt(sdc, g_mosDirty.left, g_mosDirty.top,
               g_mosDirty.right - g_mosDirty.left, g_mosDirty.bottom - g_mosDirty.top,
               g_mosDC, g_mosDirty.left, g_mosDirty.top, SRCCOPY);
    }

    void* g = 0;
    if (pCreateFromHDC(sdc, &g) == 0 && g) {
        pSetSmoothing(g, 4);
        pSetPixelOffset(g, 4);
        pSetTextRendering(g, 3);
        for (int i = 0; i < g_nAnnot; i++) {
            Annot a = g_annot[i];
            OffsetRect(&a.r, -r.left, -r.top);
            a.p1.x -= r.left; a.p1.y -= r.top;
            a.p2.x -= r.left; a.p2.y -= r.top;
            a.tpos.x -= r.left; a.tpos.y -= r.top;
            for (int k = 0; k < a.npts; k++) { a.pts[k].x -= r.left; a.pts[k].y -= r.top; }
            if (a.type == A_TEXT) {
                draw_text(g, a.text, (float)a.tpos.x, (float)a.tpos.y - 20.0f, 20.0f, a.color, TRUE);
            } else {
                draw_annot(g, &a);
            }
        }
        pDeleteGraphics(g);
    }
    BitBlt(*outDC, 0, 0, w, h, sdc, 0, 0, SRCCOPY);
    DeleteObject(sb);
    DeleteDC(sdc);

    *outBmp = bm; *ow = w; *oh = h;
    return TRUE;
}

static void tray_notify(const WCHAR* title, const WCHAR* msg, DWORD icon);

static void copy_clipboard(void) {
    if (!g_hasSel) return;
    HBITMAP bm; HDC dc; int w, h;
    if (!render_result(&bm, &dc, &w, &h)) return;

    // 取渲染结果的 32bpp 像素
    BITMAPINFO sbi;
    ZeroMemory(&sbi, sizeof(sbi));
    sbi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    sbi.bmiHeader.biWidth = w;
    sbi.bmiHeader.biHeight = -h;
    sbi.bmiHeader.biPlanes = 1;
    sbi.bmiHeader.biBitCount = 32;
    sbi.bmiHeader.biCompression = BI_RGB;
    DWORD* src = (DWORD*)malloc((size_t)w * h * 4);
    if (!src) { DeleteObject(bm); DeleteDC(dc); return; }
    GetDIBits(dc, bm, 0, h, src, &sbi, DIB_RGB_COLORS);

    // 转成 24bpp bottom-up 的标准 DIB —— 兼容性最好的形态
    int stride = ((w * 24 + 31) / 32) * 4;
    BITMAPINFOHEADER bih;
    ZeroMemory(&bih, sizeof(bih));
    bih.biSize = sizeof(BITMAPINFOHEADER);
    bih.biWidth = w;
    bih.biHeight = h;                 // 正数 = 自下而上，老软件也认
    bih.biPlanes = 1;
    bih.biBitCount = 24;
    bih.biCompression = BI_RGB;
    bih.biSizeImage = (DWORD)((size_t)stride * h);

    size_t total = sizeof(BITMAPINFOHEADER) + (size_t)stride * h;
    HGLOBAL dmem = GlobalAlloc(GMEM_MOVEABLE, total);
    HBITMAP ddb = 0;

    if (dmem) {
        BYTE* p = (BYTE*)GlobalLock(dmem);
        memcpy(p, &bih, sizeof(bih));
        BYTE* pix = p + sizeof(BITMAPINFOHEADER);
        for (int y = 0; y < h; y++) {
            BYTE* row = pix + (size_t)(h - 1 - y) * stride;
            const DWORD* srow = src + (size_t)y * w;
            for (int x = 0; x < w; x++) {
                row[x * 3 + 0] = (BYTE)(srow[x] & 0xFF);
                row[x * 3 + 1] = (BYTE)((srow[x] >> 8) & 0xFF);
                row[x * 3 + 2] = (BYTE)((srow[x] >> 16) & 0xFF);
            }
        }
        // CF_BITMAP 用的 DDB 必须在解锁前从这份 DIB 造好
        HDC screen = GetDC(0);
        ddb = CreateDIBitmap(screen, &bih, CBM_INIT, pix, (BITMAPINFO*)&bih, DIB_RGB_COLORS);
        ReleaseDC(0, screen);
        GlobalUnlock(dmem);
    }

    BOOL opened = FALSE;
    for (int i = 0; i < 6 && !opened; i++) {
        opened = OpenClipboard(g_hwnd);
        if (!opened) Sleep(25);        // 剪贴板常被别的程序短暂占用
    }
    if (opened) {
        EmptyClipboard();
        BOOL okDib = FALSE, okBmp = FALSE;
        if (dmem) okDib = SetClipboardData(CF_DIB, dmem) != 0;      // 24bpp 自下而上
        if (ddb)  okBmp = SetClipboardData(CF_BITMAP, (HANDLE)ddb) != 0;
        CloseClipboard();
        if (!okDib && !okBmp) tray_notify(L"复制失败", L"剪贴板被其他程序占用，请稍后重试", NIIF_WARNING);
    } else {
        if (dmem) GlobalFree(dmem);
        if (ddb)  DeleteObject(ddb);
        tray_notify(L"复制失败", L"剪贴板被其他程序占用，请稍后重试", NIIF_WARNING);
    }

    free(src);
    DeleteObject(bm);
    DeleteDC(dc);
}

static BOOL find_png_encoder(CLSID* out) {
    UINT num = 0, size = 0;
    if (pGetEncodersSize(&num, &size) != 0 || !size) return FALSE;
    BYTE* buf = (BYTE*)malloc(size);
    if (!buf) return FALSE;
    if (pGetEncoders(num, size, buf) != 0) { free(buf); return FALSE; }
    typedef struct {
        CLSID Clsid; GUID FormatID;
        WCHAR* MimeType; WCHAR* FormatDescription; WCHAR* FilenameExtension;
        WCHAR* CodecName; DWORD Flags; DWORD Version; DWORD SigCount; DWORD SigSize;
        BYTE* SigPattern; BYTE* SigMask;
    } CI;
    BOOL ok = FALSE;
    CI* ci = (CI*)buf;
    for (UINT i = 0; i < num; i++) {
        if (ci[i].MimeType && wcscmp(ci[i].MimeType, L"image/png") == 0) {
            *out = ci[i].Clsid;
            ok = TRUE;
            break;
        }
    }
    free(buf);
    return ok;
}

static void save_quick(void) {
    if (!g_hasSel) return;
    HBITMAP bm; HDC dc; int w, h;
    if (!render_result(&bm, &dc, &w, &h)) return;
    WCHAR desktop[MAX_PATH] = L"";
    SHGetFolderPathW(0, 0x0010, 0, 0, desktop);
    SYSTEMTIME st; GetLocalTime(&st);
    WCHAR path[MAX_PATH];
    wsprintfW(path, L"%s\\\u622A\u56FE_%04d%02d%02d_%02d%02d%02d.png",
              desktop, st.wYear, st.wMonth, st.wDay, st.wHour, st.wMinute, st.wSecond);
    void* img = 0;
    int r1 = pCreateBmpFromHBITMAP(bm, 0, &img);
    if (r1 == 0 && img) {
        int r2 = pSaveImageToFile(img, path, &CLSID_PNG, 0);
        pDisposeImage(img);
    }
    DeleteObject(bm); DeleteDC(dc);
}

static void save_as(void) {
    if (!g_hasSel) return;
    HBITMAP bm; HDC dc; int w, h;
    if (!render_result(&bm, &dc, &w, &h)) return;

    WCHAR path[MAX_PATH] = L"";
    WCHAR name[MAX_PATH];
    SYSTEMTIME st;
    GetLocalTime(&st);
    WCHAR desktop[MAX_PATH] = L"";
    SHGetFolderPathW(0, 0x0010, 0, 0, desktop);
    wsprintfW(name, L"%s\\\u622A\u56FE_%04d%02d%02d_%02d%02d%02d.png",
              desktop, st.wYear, st.wMonth, st.wDay, st.wHour, st.wMinute, st.wSecond);
    wcscpy(path, name);

    OPENFILENAMEW ofn;
    ZeroMemory(&ofn, sizeof(ofn));
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = g_hwnd;
    ofn.lpstrFilter = L"PNG 图片\0*.png\0";
    ofn.lpstrFile = path;
    ofn.nMaxFile = MAX_PATH;
    ofn.lpstrDefExt = L"png";
    ofn.Flags = OFN_OVERWRITEPROMPT;

    ShowWindow(g_hwnd, SW_HIDE);
    if (GetSaveFileNameW(&ofn)) {
        void* img = 0;
        if (pCreateBmpFromHBITMAP(bm, 0, &img) == 0 && img) {
            pSaveImageToFile(img, path, &CLSID_PNG, 0);
            pDisposeImage(img);
        }
    } else {
        ShowWindow(g_hwnd, SW_SHOW);
    }
    DeleteObject(bm);
    DeleteDC(dc);
}

// ---------------- 状态重置 ----------------
static void reset_session(void) {
    g_nAnnot = 0;
    g_tool = T_NONE;
    g_hasSel = FALSE;
    SetRect(&g_sel, 0, 0, 0, 0);
    g_mode = 0;
    g_drawing = FALSE;
    g_btnHover = -1;
    g_hintAlpha = 220;
    if (g_hintTimer) KillTimer(g_hwnd, g_hintTimer);
    g_hintTimer = SetTimer(g_hwnd, 1, 60, 0);
    if (g_edit) { DestroyWindow(g_edit); g_edit = 0; }
    ShowWindow(g_hwnd, SW_HIDE);
}

static void begin_capture(void) {
    reset_session();
    if (!grab_screen()) return;
    SetWindowPos(g_hwnd, HWND_TOPMOST, g_vx, g_vy, g_w, g_h, SWP_SHOWWINDOW);
    ShowWindow(g_hwnd, SW_SHOW);
    SetForegroundWindow(g_hwnd);
    SetFocus(g_hwnd);
    InvalidateRect(g_hwnd, 0, FALSE);
}

static void finish_and_hide(void) {
    if (g_hasSel && g_sel.right - g_sel.left > 2 && g_sel.bottom - g_sel.top > 2) {
        g_lastSel = g_sel;
        g_hasLast = TRUE;
    }
    free_surfaces();
    ShowWindow(g_hwnd, SW_HIDE);
    // 把刚释放的位图页还给系统，降低常驻占用
    SetProcessWorkingSetSize(GetCurrentProcess(), (SIZE_T)-1, (SIZE_T)-1);
}

// ---------------- 工具栏命中 ----------------
static int hit_button(int x, int y) {
    if (!g_hasSel) return -1;
    POINT p = { x, y };
    if (!PtInRect(&g_barR, p)) return -1;
    for (int i = 0; i < g_btnCount && i < 16; i++)
        if (PtInRect(&g_btnR[i], p)) return i;
    return -1;
}

static int hit_handle(int x, int y) {
    if (!g_hasSel) return 0;
    int tol = 8;        // 边
    int ctol = 13;      // 角热区更大，便于点中
    BOOL L = (x >= g_sel.left - tol && x <= g_sel.left + tol);
    BOOL R = (x >= g_sel.right - tol && x <= g_sel.right + tol);
    BOOL T = (y >= g_sel.top - tol && y <= g_sel.top + tol);
    BOOL B = (y >= g_sel.bottom - tol && y <= g_sel.bottom + tol);
    BOOL Lc = (x >= g_sel.left - ctol && x <= g_sel.left + ctol);
    BOOL Rc = (x >= g_sel.right - ctol && x <= g_sel.right + ctol);
    BOOL Tc = (y >= g_sel.top - ctol && y <= g_sel.top + ctol);
    BOOL Bc = (y >= g_sel.bottom - ctol && y <= g_sel.bottom + ctol);
    BOOL inY = (y > g_sel.top && y < g_sel.bottom);
    BOOL inX = (x > g_sel.left && x < g_sel.right);

    if (Lc && Tc) return 1 | 4;    // 左上
    if (Rc && Tc) return 2 | 4;    // 右上
    if (Lc && Bc) return 1 | 8;    // 左下
    if (Rc && Bc) return 2 | 8;    // 右下
    if (L && inY) return 1;
    if (R && inY) return 2;
    if (T && inX) return 4;
    if (B && inX) return 8;
    return 0;
}

// 根据鼠标位置切换光标形状
static void update_cursor(HWND h, int cx, int cy) {
    if (g_mode == 3) return;          // 正在拖拽调整，保持当前形状
    LPCWSTR idc = IDC_CROSS;
    if (g_hasSel) {
        if (hit_button(cx, cy) >= 0) {
            idc = IDC_HAND;
        } else {
            int d = hit_handle(cx, cy);
            if (d) {
                if (d == (1 | 4) || d == (2 | 8))      idc = IDC_SIZENWSE;
                else if (d == (2 | 4) || d == (1 | 8)) idc = IDC_SIZENESW;
                else if (d == 1 || d == 2)             idc = IDC_SIZEWE;
                else                                   idc = IDC_SIZENS;
            } else if (!g_tool && hit_annot(cx, cy) >= 0) {
                idc = IDC_HAND;            // 悬停在标注上：可点选
            } else if (!g_tool &&
                       cx > g_sel.left && cx < g_sel.right &&
                       cy > g_sel.top && cy < g_sel.bottom) {
                idc = IDC_SIZEALL;
            }
        }
    }
    SetCursor(LoadCursorW(0, idc));
}

static void normalize_sel(void) {
    if (g_sel.right < g_sel.left) {
        int t = g_sel.left; g_sel.left = g_sel.right; g_sel.right = t;
    }
    if (g_sel.bottom < g_sel.top) {
        int t = g_sel.top; g_sel.top = g_sel.bottom; g_sel.bottom = t;
    }
}


static void commit_text(void);

static LRESULT CALLBACK EditProc(HWND h, UINT m, WPARAM w, LPARAM l) {
    if (m == WM_KEYDOWN) {
        if (w == VK_RETURN) { PostMessageW(g_hwnd, WM_APP + 2, 0, 0); return 0; }
        if (w == VK_ESCAPE) { PostMessageW(g_hwnd, WM_APP + 3, 0, 0); return 0; }
    } else if (m == WM_CHAR) {
        if (w == VK_RETURN || w == VK_ESCAPE) return 0;
    } else if (m == WM_CTLCOLOREDIT) {
        HDC dc = (HDC)w;
        SetTextColor(dc, RGB(255, 255, 255));
        SetBkColor(dc, RGB(32, 32, 35));
        return (LRESULT)g_editBrush;
    }
    return CallWindowProcW(g_editPrev, h, m, w, l);
}

static void start_text_input(int x, int y) {
    if (g_edit) { DestroyWindow(g_edit); g_edit = 0; }
    g_textPos.x = x; g_textPos.y = y;
    int w = 200, h = 32;
    int px = clamp(x, 2, g_w - w - 2);
    int py = clamp(y - h - 4, 2, g_h - h - 2);
    g_edit = CreateWindowExW(0, L"EDIT", L"",
        WS_CHILD | WS_VISIBLE | ES_AUTOHSCROLL,
        px, py, w, h, g_hwnd, (HMENU)ID_EDIT, g_inst, 0);
    if (!g_edit) return;
    if (!g_editBrush) g_editBrush = CreateSolidBrush(RGB(32, 32, 35));
    g_editPrev = (WNDPROC)SetWindowLongPtrW(g_edit, GWLP_WNDPROC, (LONG_PTR)EditProc);
    HFONT f = CreateFontW(20, 0, 0, 0, FW_BOLD, 0, 0, 0, DEFAULT_CHARSET,
                          0, 0, CLEARTYPE_QUALITY, 0, L"Microsoft YaHei");
    SendMessageW(g_edit, WM_SETFONT, (WPARAM)f, TRUE);
    SetFocus(g_edit);
}

static void commit_text(void) {
    if (!g_edit) return;
    HWND e = g_edit;
    g_edit = 0;
    WCHAR buf[200] = L"";
    GetWindowTextW(e, buf, 200);
    if (buf[0] && g_nAnnot < MAX_ANNOT) {
        Annot* a = &g_annot[g_nAnnot++];
        ZeroMemory(a, sizeof(*a));
        a->type = A_TEXT;
        a->color = g_color;
        a->tpos = g_textPos;
        wcsncpy(a->text, buf, 199);
    }
    ShowWindow(e, SW_HIDE);
    DestroyWindow(e);
    SetFocus(g_hwnd);
    InvalidateRect(g_hwnd, 0, FALSE);
}

// ---------------- 窗口过程 ----------------
static void on_lbuttondown(int x, int y) {
    if (g_edit) { commit_text(); return; }

    int b = hit_button(x, y);
    if (b >= 0) {
        if (b == 0) {
            g_tool = T_NONE;              // 选择/移动
        } else if (b <= 6) {
            g_tool = (g_tool == b) ? T_NONE : b;
        } else if (b == 7) {
            if (g_selAnnot >= 0 && g_selAnnot < g_nAnnot) delete_selected_annot();
            else if (g_nAnnot > 0) g_nAnnot--;
            else if (g_mosUsed) free_mosaic();
        } else if (b == 8) {
            if (g_hasSel) { copy_clipboard(); finish_and_hide(); }
        } else if (b == 9) {
            if (g_hasSel) { save_as(); finish_and_hide(); }
        } else if (b == 10) {
            finish_and_hide();
        }
        InvalidateRect(g_hwnd, 0, FALSE);
        return;
    }

    if (g_hasSel) {
        int d = hit_handle(x, y);
        if (d) { g_mode = 3; g_resizeDir = d; return; }
        if (x > g_sel.left && x < g_sel.right && y > g_sel.top && y < g_sel.bottom) {
            if (g_tool == T_NONE) {
                int ai = hit_annot(x, y);
                if (ai >= 0) {                 // 点中已有标注 → 选中并准备拖动
                    g_selAnnot = ai;
                    g_mode = 5;
                    g_dragFrom.x = x; g_dragFrom.y = y;
                    InvalidateRect(g_hwnd, 0, FALSE);
                    return;
                }
                g_selAnnot = -1;               // 点空白取消选中
                g_mode = 2;
                g_moveLast.x = x; g_moveLast.y = y;
                return;
            }
            if (g_tool == T_TEXT) { start_text_input(x, y); return; }
            if (g_tool == T_MOSAIC) {
                g_mode = 4; g_drawing = TRUE;
                g_temp.type = A_MOSAIC;
                mosaic_dab(x, y);
                InvalidateRect(g_hwnd, 0, FALSE);
                return;
            }
            g_mode = 4;
            g_drawing = TRUE;
            ZeroMemory(&g_temp, sizeof(g_temp));
            g_temp.color = g_color;
            g_temp.w = g_penW;
            if (g_tool == T_RECT || g_tool == T_ELLIPSE || g_tool == T_MOSAIC) {
                g_temp.type = (g_tool == T_RECT) ? A_RECT : (g_tool == T_ELLIPSE ? A_ELLIPSE : A_MOSAIC);
                SetRect(&g_temp.r, x, y, x, y);
            } else if (g_tool == T_ARROW) {
                g_temp.type = A_ARROW;
                g_temp.p1.x = x; g_temp.p1.y = y;
                g_temp.p2.x = x; g_temp.p2.y = y;
            } else if (g_tool == T_PEN) {
                g_temp.type = A_PEN;
                g_temp.npts = 0;
                g_temp.pts[g_temp.npts].x = x;
                g_temp.pts[g_temp.npts].y = y;
                g_temp.npts = 1;
            }
            return;
        }
    }

    g_nAnnot = 0;
    g_selAnnot = -1;
    g_hasSel = FALSE;
    free_mosaic();
    g_sel.left = x; g_sel.top = y; g_sel.right = x; g_sel.bottom = y;
    g_mode = 1;
    g_dragFrom.x = x; g_dragFrom.y = y;
}

static void on_mousemove(int x, int y) {
    g_hover.x = x; g_hover.y = y;
    g_tracking = TRUE;

    if (g_mode == 1) {
        g_sel.left = min(g_dragFrom.x, x);
        g_sel.right = max(g_dragFrom.x, x);
        g_sel.top = min(g_dragFrom.y, y);
        g_sel.bottom = max(g_dragFrom.y, y);
        if (g_sel.right - g_sel.left > 2 && g_sel.bottom - g_sel.top > 2) {
            g_hasSel = TRUE;
            place_bar();
        }
        InvalidateRect(g_hwnd, 0, FALSE);
        return;
    }
    if (g_mode == 3) {
        if (g_resizeDir & 1) g_sel.left = x;
        if (g_resizeDir & 2) g_sel.right = x;
        if (g_resizeDir & 4) g_sel.top = y;
        if (g_resizeDir & 8) g_sel.bottom = y;
        normalize_sel();
        place_bar();
        InvalidateRect(g_hwnd, 0, FALSE);
        return;
    }
    if (g_mode == 5 && g_selAnnot >= 0 && g_selAnnot < g_nAnnot) {
        int dx = x - g_dragFrom.x, dy = y - g_dragFrom.y;
        if (dx || dy) {
            g_dragFrom.x = x; g_dragFrom.y = y;
            Annot* a = &g_annot[g_selAnnot];
            OffsetRect(&a->r, dx, dy);
            a->p1.x += dx; a->p1.y += dy;
            a->p2.x += dx; a->p2.y += dy;
            a->tpos.x += dx; a->tpos.y += dy;
            for (int k = 0; k < a->npts; k++) {
                a->pts[k].x += dx;
                a->pts[k].y += dy;
            }
            InvalidateRect(g_hwnd, 0, FALSE);
        }
        return;
    }
    if (g_mode == 2) {
        int dx = x - g_moveLast.x, dy = y - g_moveLast.y;
        g_moveLast.x = x; g_moveLast.y = y;
        OffsetRect(&g_sel, dx, dy);
        for (int i = 0; i < g_nAnnot; i++) {
            OffsetRect(&g_annot[i].r, dx, dy);
            g_annot[i].p1.x += dx; g_annot[i].p1.y += dy;
            g_annot[i].p2.x += dx; g_annot[i].p2.y += dy;
            g_annot[i].tpos.x += dx; g_annot[i].tpos.y += dy;
            for (int k = 0; k < g_annot[i].npts; k++) {
                g_annot[i].pts[k].x += dx;
                g_annot[i].pts[k].y += dy;
            }
        }
        place_bar();
        InvalidateRect(g_hwnd, 0, FALSE);
        return;
    }
    if (g_mode == 4 && g_drawing) {
        if (g_tool == T_MOSAIC) {
            mosaic_dab(x, y);
            InvalidateRect(g_hwnd, 0, FALSE);
            return;
        }
        BOOL shift = (GetKeyState(VK_SHIFT) & 0x8000) != 0;
        if (g_temp.type == A_RECT || g_temp.type == A_ELLIPSE || g_temp.type == A_MOSAIC) {
            int nx = x, ny = y;
            if (shift) {                       // 正方形 / 正圆
                int ww = x - g_dragFrom.x, hh = y - g_dragFrom.y;
                int m = (ww > 0 ? ww : -ww), m2 = (hh > 0 ? hh : -hh);
                if (m2 > m) m = m2;
                nx = g_dragFrom.x + (ww < 0 ? -m : m);
                ny = g_dragFrom.y + (hh < 0 ? -m : m);
            }
            SetRect(&g_temp.r, min(g_dragFrom.x, nx), min(g_dragFrom.y, ny),
                    max(g_dragFrom.x, nx), max(g_dragFrom.y, ny));
        } else if (g_temp.type == A_ARROW) {
            if (shift) {                       // 吸附 45°
                double dx = x - g_dragFrom.x, dy = y - g_dragFrom.y;
                double ang = atan2(dy, dx);
                double snap = 3.14159265358979 / 4.0;
                ang = floor(ang / snap + 0.5) * snap;
                double len = sqrt(dx * dx + dy * dy);
                x = g_dragFrom.x + (int)(len * cos(ang));
                y = g_dragFrom.y + (int)(len * sin(ang));
            }
            g_temp.p2.x = x; g_temp.p2.y = y;
        } else if (g_temp.type == A_PEN && g_temp.npts < MAX_PTS) {
            int lx = g_temp.pts[g_temp.npts - 1].x, ly = g_temp.pts[g_temp.npts - 1].y;
            if (abs(lx - x) + abs(ly - y) > 2) {
                g_temp.pts[g_temp.npts].x = x;
                g_temp.pts[g_temp.npts].y = y;
                g_temp.npts++;
            }
        }
        InvalidateRect(g_hwnd, 0, FALSE);
        return;
    }

    update_cursor(g_hwnd, x, y);
    int hb = hit_button(x, y);
    if (hb != g_btnHover) {
        g_btnHover = hb;
        InvalidateRect(g_hwnd, 0, FALSE);
    }
    if (!g_hasSel) InvalidateRect(g_hwnd, 0, FALSE);
}

static void on_lbuttonup(void) {
    if (g_mode == 1) {
        g_mode = 0;
        normalize_sel();
        if (g_sel.right - g_sel.left > 2 && g_sel.bottom - g_sel.top > 2) {
            g_hasSel = TRUE;
            place_bar();
        }
    } else if (g_mode == 3) {
        g_mode = 0;
        normalize_sel();
        free_mosaic();      // 选区尺寸变了，马赛克图层失效
        place_bar();
    } else if (g_mode == 2) {
        g_mode = 0;
        free_mosaic();      // 选区位移后马赛克对应内容已变
    } else if (g_mode == 5) {
        g_mode = 0;
    } else if (g_mode == 4 && g_drawing) {
        g_drawing = FALSE;
        g_mode = 0;
        if (g_tool == T_MOSAIC) { InvalidateRect(g_hwnd, 0, FALSE); return; }
        BOOL ok = FALSE;
        if (g_temp.type == A_RECT || g_temp.type == A_ELLIPSE) {
            ok = (g_temp.r.right - g_temp.r.left) > 4 && (g_temp.r.bottom - g_temp.r.top) > 4;
        } else if (g_temp.type == A_ARROW) {
            ok = abs(g_temp.p2.x - g_temp.p1.x) + abs(g_temp.p2.y - g_temp.p1.y) > 6;
        } else if (g_temp.type == A_PEN) {
            ok = g_temp.npts > 1;
        } else if (g_temp.type == A_MOSAIC) {
            if ((g_temp.r.right - g_temp.r.left) > 4 && (g_temp.r.bottom - g_temp.r.top) > 4) {
                g_temp.mosaic = bake_mosaic(g_temp.r, 10);
                ok = g_temp.mosaic != 0;
            }
        }
        if (ok && g_nAnnot < MAX_ANNOT) g_annot[g_nAnnot++] = g_temp;
    }
    InvalidateRect(g_hwnd, 0, FALSE);
}


// ---------------- 配置读写 ----------------
static void init_ini_path(void) {
    WCHAR exe[MAX_PATH];
    GetModuleFileNameW(0, exe, MAX_PATH);
    wcscpy(g_iniPath, exe);
    WCHAR* dot = wcsrchr(g_iniPath, L'.');
    if (dot) *dot = 0;
    wcscat(g_iniPath, L".ini");
}

static void load_config(void) {
    g_hotkeyIdx = GetPrivateProfileIntW(L"main", L"hotkey", 0, g_iniPath);
    g_autostart = GetPrivateProfileIntW(L"main", L"autostart", 0, g_iniPath);
    g_startCap  = GetPrivateProfileIntW(L"main", L"startcapture", 0, g_iniPath);
    if (g_hotkeyIdx < 0 || g_hotkeyIdx >= HOTKEY_COUNT) g_hotkeyIdx = 0;
}

static void store_int(const WCHAR* key, int v) {
    WCHAR buf[16];
    wsprintfW(buf, L"%d", v);
    WritePrivateProfileStringW(L"main", key, buf, g_iniPath);
}

static void save_config(void) {
    store_int(L"hotkey", g_hotkeyIdx);
    store_int(L"autostart", g_autostart);
    store_int(L"startcapture", g_startCap);
}


// 微信是否在运行（微信 3.x 为 WeChat.exe，4.x 为 Weixin.exe）
static BOOL is_wechat_running(void) {
    HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (snap == INVALID_HANDLE_VALUE) return FALSE;
    PROCESSENTRY32W pe;
    pe.dwSize = sizeof(pe);
    BOOL found = FALSE;
    if (Process32FirstW(snap, &pe)) {
        do {
            if (_wcsicmp(pe.szExeFile, L"WeChat.exe") == 0 ||
                _wcsicmp(pe.szExeFile, L"Weixin.exe") == 0) {
                found = TRUE;
                break;
            }
        } while (Process32NextW(snap, &pe));
    }
    CloseHandle(snap);
    return found;
}

static void apply_hotkey(void) {
    if (g_hotkeyRegistered) {
        UnregisterHotKey(g_hwnd, ID_HOTKEY);
        g_hotkeyRegistered = 0;
    }
    int i = g_hotkeyIdx;
    if (i < 0 || i >= HOTKEY_COUNT) i = 0;

    // 微信优先：选了 Alt+A 而微信在运行，就主动让位给 Ctrl+Alt+A
    g_wechatWas = is_wechat_running();
    g_hotkeyShifted = FALSE;
    if (i == HK_ALT_A && g_wechatWas) {
        i = HK_CTRL_ALT_A;
        g_hotkeyShifted = TRUE;
    }

    g_effHotkey = i;
    g_hotkeyRegistered = RegisterHotKey(g_hwnd, ID_HOTKEY, HOTKEYS[i].mods, HOTKEYS[i].vk) != 0;

    // 让位用的 Ctrl+Alt+A 若也被占用，再退一级到 Ctrl+Alt+S
    if (!g_hotkeyRegistered && g_hotkeyShifted) {
        i = 3;                                  // HOTKEYS[3] == Ctrl+Alt+S
        g_effHotkey = i;
        g_hotkeyRegistered = RegisterHotKey(g_hwnd, ID_HOTKEY, HOTKEYS[i].mods, HOTKEYS[i].vk) != 0;
    }

    // 只有选 Alt+A 时才需要盯着微信进程
    if (g_hotkeyIdx == HK_ALT_A) {
        if (!g_watchTimer) g_watchTimer = SetTimer(g_hwnd, 2, 3000, 0);
    } else if (g_watchTimer) {
        KillTimer(g_hwnd, 2);
        g_watchTimer = 0;
    }
}

static void set_autostart(int on) {
    HKEY k;
    if (RegOpenKeyExW(HKEY_CURRENT_USER, RUN_KEY, 0, KEY_SET_VALUE, &k) != ERROR_SUCCESS) return;
    if (on) {
        WCHAR exe[MAX_PATH];
        GetModuleFileNameW(0, exe, MAX_PATH);
        WCHAR cmd[MAX_PATH + 4];
        wsprintfW(cmd, L"\"%s\"", exe);
        RegSetValueExW(k, L"QingJieLite", 0, REG_SZ, (const BYTE*)cmd,
                       (DWORD)((wcslen(cmd) + 1) * sizeof(WCHAR)));
    } else {
        RegDeleteValueW(k, L"QingJieLite");
    }
    RegCloseKey(k);
}

static void tray_notify(const WCHAR* title, const WCHAR* msg, DWORD icon) {
    NOTIFYICONDATAW nid;
    ZeroMemory(&nid, sizeof(nid));
    nid.cbSize = sizeof(nid);
    nid.hWnd = g_hwnd;
    nid.uID = 1;
    nid.uFlags = NIF_INFO;
    nid.dwInfoFlags = icon;
    wcsncpy(nid.szInfoTitle, title, 63);
    wcsncpy(nid.szInfo, msg, 255);
    Shell_NotifyIconW(NIM_MODIFY, &nid);
}


// ---------------- 设置窗口 ----------------
static HWND mk_ctl(HWND parent, const WCHAR* cls, const WCHAR* text, DWORD style,
                   int x, int y, int w, int h, int id) {
    HWND c = CreateWindowExW(0, cls, text, WS_CHILD | WS_VISIBLE | style,
                             x, y, w, h, parent, (HMENU)(INT_PTR)id, g_inst, 0);
    if (c && g_uiFont) SendMessageW(c, WM_SETFONT, (WPARAM)g_uiFont, TRUE);
    return c;
}

static void open_settings(void);

static LRESULT CALLBACK SettingsProc(HWND h, UINT m, WPARAM w, LPARAM l) {
    switch (m) {
    case WM_CREATE: {
        int s = g_uiScale, P = 20 * s;
        RECT rc; GetClientRect(h, &rc);
        int cw = rc.right, ch = rc.bottom;

        mk_ctl(h, L"STATIC", L"截图热键", SS_LEFT, P, P + 3 * s, 90 * s, 22 * s, 0);
        g_cbHotkey = mk_ctl(h, L"COMBOBOX", L"", CBS_DROPDOWNLIST | WS_VSCROLL,
                            P + 96 * s, P, 170 * s, 220 * s, IDC_HOTKEY);
        for (int i = 0; i < HOTKEY_COUNT; i++)
            SendMessageW(g_cbHotkey, CB_ADDSTRING, 0, (LPARAM)HOTKEYS[i].name);
        if (g_hotkeyIdx >= 0 && g_hotkeyIdx < HOTKEY_COUNT)
            SendMessageW(g_cbHotkey, CB_SETCURSEL, (WPARAM)g_hotkeyIdx, 0);

        g_chkAuto = mk_ctl(h, L"BUTTON", L"开机自动启动", BS_AUTOCHECKBOX,
                           P, P + 46 * s, 260 * s, 22 * s, IDC_AUTO);
        SendMessageW(g_chkAuto, BM_SETCHECK, g_autostart ? BST_CHECKED : BST_UNCHECKED, 0);

        g_chkStart = mk_ctl(h, L"BUTTON", L"程序启动后立即进入截图", BS_AUTOCHECKBOX,
                            P, P + 76 * s, 300 * s, 22 * s, IDC_START);
        SendMessageW(g_chkStart, BM_SETCHECK, g_startCap ? BST_CHECKED : BST_UNCHECKED, 0);

        mk_ctl(h, L"STATIC", L"配置保存在程序目录下的 QingJie.ini", SS_LEFT,
               P, P + 116 * s, 330 * s, 20 * s, 0);

        int bw = 78 * s, bh = 26 * s, by = ch - P - bh;
        mk_ctl(h, L"BUTTON", L"确定", BS_DEFPUSHBUTTON | WS_TABSTOP,
               cw - P - bw * 2 - 10 * s, by, bw, bh, IDC_OK);
        mk_ctl(h, L"BUTTON", L"取消", BS_PUSHBUTTON | WS_TABSTOP,
               cw - P - bw, by, bw, bh, IDC_CANCEL);
        return 0;
    }
    case WM_COMMAND:
        if (LOWORD(w) == IDC_OK) {
            int idx = (int)SendMessageW(g_cbHotkey, CB_GETCURSEL, 0, 0);
            if (idx >= 0 && idx < HOTKEY_COUNT) g_hotkeyIdx = idx;
            g_autostart = SendMessageW(g_chkAuto, BM_GETCHECK, 0, 0) == BST_CHECKED;
            g_startCap  = SendMessageW(g_chkStart, BM_GETCHECK, 0, 0) == BST_CHECKED;
            save_config();
            apply_hotkey();
            set_autostart(g_autostart);
            if (!g_hotkeyRegistered)
                MessageBoxW(h, L"这个热键已被其他程序占用，换一个试试。", L"提示", MB_ICONWARNING);
            WCHAR tip[128];
            if (g_hotkeyShifted)
                wsprintfW(tip, L"微信在运行，已自动改用 %s", HOTKEYS[g_effHotkey].name);
            else
                wsprintfW(tip, L"按 %s 随时截图", HOTKEYS[g_effHotkey].name);
            tray_notify(L"设置已保存", tip, NIIF_INFO);
            DestroyWindow(h);
        } else if (LOWORD(w) == IDC_CANCEL) {
            DestroyWindow(h);
        }
        return 0;
    case WM_CLOSE:
        DestroyWindow(h);
        return 0;
    case WM_DESTROY:
        g_setWnd = 0;
        g_cbHotkey = g_chkAuto = g_chkStart = 0;
        return 0;
    }
    return DefWindowProcW(h, m, w, l);
}

static void open_settings(void) {
    if (g_setWnd) { SetForegroundWindow(g_setWnd); return; }

    WNDCLASSEXW wc;
    ZeroMemory(&wc, sizeof(wc));
    wc.cbSize = sizeof(wc);
    wc.style = CS_HREDRAW | CS_VREDRAW;
    wc.lpfnWndProc = SettingsProc;
    wc.hInstance = g_inst;
    wc.hCursor = LoadCursorW(0, IDC_ARROW);
    wc.hbrBackground = (HBRUSH)(COLOR_BTNFACE + 1);
    wc.lpszClassName = L"QingJieSettings";
    RegisterClassExW(&wc);

    int s = g_uiScale;
    RECT rc = { 0, 0, 380 * s, 210 * s };
    AdjustWindowRect(&rc, WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU, FALSE);
    int W = rc.right - rc.left, H = rc.bottom - rc.top;
    int sw = GetSystemMetrics(SM_CXSCREEN), sh = GetSystemMetrics(SM_CYSCREEN);

    g_setWnd = CreateWindowExW(WS_EX_TOOLWINDOW, L"QingJieSettings", L"轻截 Lite · 设置",
                               WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU,
                               (sw - W) / 2, (sh - H) / 3, W, H,
                               0, 0, g_inst, 0);
    if (!g_setWnd) return;
    ShowWindow(g_setWnd, SW_SHOW);
    SetForegroundWindow(g_setWnd);
}

static void tray_menu(void) {
    HMENU m = CreatePopupMenu();
    WCHAR snapItem[64];
    int hi = g_effHotkey;
    if (hi < 0 || hi >= HOTKEY_COUNT) hi = g_hotkeyIdx;
    if (hi < 0 || hi >= HOTKEY_COUNT) hi = 0;
    wsprintfW(snapItem, L"开始截图  (%s)", HOTKEYS[hi].name);
    AppendMenuW(m, MF_STRING, 1, snapItem);
    AppendMenuW(m, MF_STRING, 4, L"设置…");
    AppendMenuW(m, MF_SEPARATOR, 0, 0);
    AppendMenuW(m, MF_STRING, 3, L"退出");
    POINT p;
    GetCursorPos(&p);
    SetForegroundWindow(g_hwnd);
    int cmd = TrackPopupMenu(m, TPM_RETURNCMD | TPM_RIGHTBUTTON, p.x, p.y, 0, g_hwnd, 0);
    DestroyMenu(m);
    if (cmd == 1) begin_capture();
    else if (cmd == 4) open_settings();
    else if (cmd == 3) PostQuitMessage(0);
}

static void add_tray(void) {
    NOTIFYICONDATAW nid;
    ZeroMemory(&nid, sizeof(nid));
    nid.cbSize = sizeof(nid);
    nid.hWnd = g_hwnd;
    nid.uID = 1;
    nid.uFlags = NIF_ICON | NIF_MESSAGE | NIF_TIP;
    nid.uCallbackMessage = WM_TRAY;
    nid.hIcon = g_icon;
    {
        WCHAR tip[128];
        int hi = g_effHotkey;
        if (hi < 0 || hi >= HOTKEY_COUNT) hi = g_hotkeyIdx;
        if (hi < 0 || hi >= HOTKEY_COUNT) hi = 0;
        wsprintfW(tip, L"%s  ·  %s 截图", APP_NAME, HOTKEYS[hi].name);
        wcsncpy(nid.szTip, tip, 127);
    }
    Shell_NotifyIconW(NIM_ADD, &nid);
}

static HICON make_icon(void) {
    int S = 32;
    HDC dc = 0;
    void* bits = 0;
    HBITMAP bm = make_dib(&dc, S, S, &bits);
    if (!bm) return LoadIconW(0, IDI_APPLICATION);
    void* g = 0;
    if (pCreateFromHDC(dc, &g) == 0 && g) {
        pSetSmoothing(g, 4);
        void* br = 0;
        pCreateSolidFill(argb(255, 7, 193, 96), &br);
        fill_round(g, br, 2, 2, S - 4, S - 4, 8);
        pDeleteBrush(br);
        void* wp = 0;
        pCreatePen1(argb(255, 255, 255, 255), 2.4f, 2, &wp);
        pDrawRect(g, wp, 9, 9, 14, 14);
        pDeletePen(wp);
        pDeleteGraphics(g);
    }
    HBITMAP mask = CreateBitmap(S, S, 1, 1, 0);
    ICONINFO ii;
    ii.fIcon = TRUE; ii.xHotspot = 0; ii.yHotspot = 0;
    ii.hbmMask = mask; ii.hbmColor = bm;
    HICON ic = CreateIconIndirect(&ii);
    DeleteObject(mask);
    DeleteObject(bm);
    DeleteDC(dc);
    return ic ? ic : LoadIconW(0, IDI_APPLICATION);
}

static LRESULT CALLBACK WndProc(HWND h, UINT m, WPARAM w, LPARAM l) {
    switch (m) {
    case WM_CREATE:
        g_hwnd = h;
        add_tray();
        return 0;

    case WM_TRAY:
        if (LOWORD(l) == WM_RBUTTONUP) tray_menu();
        else if (LOWORD(l) == WM_LBUTTONUP) begin_capture();
        return 0;

    case WM_HOTKEY:
        if (w == ID_HOTKEY) begin_capture();
        return 0;

    case WM_APP + 2:
        commit_text();
        return 0;

    case WM_APP + 3:
        if (g_edit) {
            HWND e = g_edit;
            g_edit = 0;
            DestroyWindow(e);
            SetFocus(h);
            InvalidateRect(h, 0, FALSE);
        }
        return 0;

    case WM_TIMER:
        if (w == 2) {
            BOOL now = is_wechat_running();
            if (now != g_wechatWas) {
                g_wechatWas = now;
                apply_hotkey();
                if (g_hotkeyShifted) {
                    WCHAR m[160];
                    wsprintfW(m, L"检测到微信在运行，已让出 Alt+A，改用 %s",
                              HOTKEYS[g_effHotkey].name);
                    tray_notify(L"热键已自动让位", m, NIIF_INFO);
                } else if (g_hotkeyIdx == HK_ALT_A && !now) {
                    WCHAR m[128];
                    wsprintfW(m, L"微信已退出，热键已切回 %s", HOTKEYS[g_effHotkey].name);
                    tray_notify(L"热键已恢复", m, NIIF_INFO);
                }
            }
            return 0;
        }
        if (w == 1) {
            g_hintAlpha -= 4;
            if (g_hintAlpha <= 0) {
                g_hintAlpha = 0;
                KillTimer(h, 1);
                g_hintTimer = 0;
            }
            InvalidateRect(h, 0, FALSE);
        }
        return 0;

    case WM_PAINT: {
        PAINTSTRUCT ps;
        HDC dc = BeginPaint(h, &ps);
        if (g_shotDC) paint(dc);
        EndPaint(h, &ps);
        return 0;
    }

    case WM_ERASEBKGND:
        return 1;

    case WM_LBUTTONDOWN:
        on_lbuttondown(GET_X_LPARAM(l), GET_Y_LPARAM(l));
        return 0;

    case WM_MOUSEMOVE:
        on_mousemove(GET_X_LPARAM(l), GET_Y_LPARAM(l));
        return 0;

    case WM_LBUTTONUP:
        on_lbuttonup();
        return 0;

    case WM_MOUSEWHEEL: {
        int delta = GET_WHEEL_DELTA_WPARAM(w);
        if (g_selAnnot >= 0 && g_selAnnot < g_nAnnot) {
            Annot* a = &g_annot[g_selAnnot];
            a->w += (delta > 0) ? 1 : -1;
            if (a->w < 1) a->w = 1;
            if (a->w > 16) a->w = 16;
            InvalidateRect(h, 0, FALSE);
            return 0;
        }
        if (g_hasSel && g_tool) {
            if (g_tool == T_MOSAIC) {
                g_mosRadius += (delta > 0) ? 4 : -4;
                if (g_mosRadius < 8) g_mosRadius = 8;
                if (g_mosRadius > 64) g_mosRadius = 64;
            } else if (g_tool != T_TEXT) {
                g_penW += (delta > 0) ? 1 : -1;
                if (g_penW < 1) g_penW = 1;
                if (g_penW > 12) g_penW = 12;
            }
            InvalidateRect(h, 0, FALSE);
        }
        return 0;
    }

    case WM_LBUTTONDBLCLK: {
        int x = GET_X_LPARAM(l), y = GET_Y_LPARAM(l);
        if (g_hasSel && !g_tool && !g_edit &&
            x > g_sel.left && x < g_sel.right && y > g_sel.top && y < g_sel.bottom) {
            copy_clipboard();
            finish_and_hide();
            return 0;
        }
        break;
    }

    case WM_RBUTTONUP:
        if (g_edit) commit_text();
        else finish_and_hide();
        return 0;

    case WM_SETCURSOR:
        if (g_shotDC && LOWORD(l) == HTCLIENT) {
            POINT pt;
            GetCursorPos(&pt);
            RECT wr;
            GetWindowRect(h, &wr);
            update_cursor(h, pt.x - wr.left, pt.y - wr.top);
            return TRUE;
        }
        break;

    case WM_KEYDOWN:
        if (g_edit) break;
        if (w == VK_ESCAPE) {
            if (g_selAnnot >= 0) {          // 先取消选中
                g_selAnnot = -1;
                InvalidateRect(h, 0, FALSE);
                return 0;
            }
            if (g_tool) {                   // 再取消当前工具
                g_tool = T_NONE;
                InvalidateRect(h, 0, FALSE);
                return 0;
            }
            finish_and_hide();              // 都没有才退出
            return 0;
        }
        if (w == VK_RETURN) {
            if (g_hasSel) { copy_clipboard(); finish_and_hide(); }
            return 0;
        }
        if (w == VK_DELETE || w == VK_BACK) {
            if (g_selAnnot >= 0 && g_selAnnot < g_nAnnot) delete_selected_annot();
            else if (g_nAnnot > 0) g_nAnnot--;
            else if (g_mosUsed) free_mosaic();
            InvalidateRect(h, 0, FALSE);
            return 0;
        }
        if (w >= VK_LEFT && w <= VK_DOWN) {
            if (g_hasSel) {
                int step = (GetKeyState(VK_SHIFT) & 0x8000) ? 10 : 1;
                int dx = 0, dy = 0;
                if (w == VK_LEFT) dx = -step;
                else if (w == VK_RIGHT) dx = step;
                else if (w == VK_UP) dy = -step;
                else dy = step;
                OffsetRect(&g_sel, dx, dy);
                for (int i = 0; i < g_nAnnot; i++) {
                    OffsetRect(&g_annot[i].r, dx, dy);
                    g_annot[i].p1.x += dx; g_annot[i].p1.y += dy;
                    g_annot[i].p2.x += dx; g_annot[i].p2.y += dy;
                    g_annot[i].tpos.x += dx; g_annot[i].tpos.y += dy;
                    for (int k = 0; k < g_annot[i].npts; k++) {
                        g_annot[i].pts[k].x += dx;
                        g_annot[i].pts[k].y += dy;
                    }
                }
                if (g_mosUsed) free_mosaic();
                place_bar();
                InvalidateRect(h, 0, FALSE);
            }
            return 0;
        }
        if (w == 'C') {
            g_colorIdx = (g_colorIdx + 1) % 6;
            g_color = COLORS[g_colorIdx];
            if (g_selAnnot >= 0 && g_selAnnot < g_nAnnot)
                g_annot[g_selAnnot].color = g_color;
            InvalidateRect(h, 0, FALSE);
            return 0;
        }
        if (w == 'F') {
            SetRect(&g_sel, 0, 0, g_w, g_h);
            g_hasSel = TRUE;
            free_mosaic();
            place_bar();
            InvalidateRect(h, 0, FALSE);
            return 0;
        }
        if (w == 'R' && g_hasLast && !g_hasSel) {
            g_sel = g_lastSel;
            g_hasSel = TRUE;
            free_mosaic();
            place_bar();
            InvalidateRect(h, 0, FALSE);
            return 0;
        }
        if (GetKeyState(VK_CONTROL) & 0x8000) {
            if (w == 'Z') {
                if (g_nAnnot > 0) g_nAnnot--;
                else if (g_mosUsed) free_mosaic();
                InvalidateRect(h, 0, FALSE);
                return 0;
            }
            if (w == 'S') {
                if (g_hasSel) {
                    if (GetKeyState(VK_SHIFT) & 0x8000) { save_as(); }
                    else { save_quick(); }
                    finish_and_hide();
                }
                return 0;
            }
            if (w == 'A') {
                SetRect(&g_sel, 0, 0, g_w, g_h);
                g_hasSel = TRUE;
                place_bar();
                InvalidateRect(h, 0, FALSE);
                return 0;
            }
            if (w == 'C') { if (g_hasSel) { copy_clipboard(); finish_and_hide(); } return 0; }
        }
        if (w >= '1' && w <= '6') {
            g_tool = (int)(w - '1') + 1;
            InvalidateRect(h, 0, FALSE);
            return 0;
        }
        break;

    case WM_DESTROY:
        if (g_watchTimer) KillTimer(h, 2);
        if (g_hotkeyRegistered) UnregisterHotKey(h, ID_HOTKEY);
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(h, m, w, l);
}


// ---------------- 自检（不显示界面） ----------------
static void run_selftest(void) {
    WCHAR path[MAX_PATH];
    GetModuleFileNameW(0, path, MAX_PATH);
    WCHAR* dot = wcsrchr(path, L'.');
    if (dot) *dot = 0;
    wcscat(path, L"_selftest.txt");
    FILE* f = _wfopen(path, L"w");
    if (!f) return;

    int pass = 0, fail = 0;
#define T(...)  do { fprintf(f, __VA_ARGS__); fputc('\n', f); fflush(f); } while (0)
#define CK(c, name) do { if (c) { pass++; T("  PASS  %s", name); } \
                         else   { fail++; T("  FAIL  %s", name); } } while (0)

    T("=== QingJie selftest ===");

    BOOL okGrab = grab_screen();
    CK(okGrab, "grab_screen");
    T("        screen %d x %d   shotBits=%p", g_w, g_h, g_shotBits);

    SetRect(&g_sel, 100, 100, 900, 700);
    g_hasSel = TRUE;
    place_bar();
    T("        bar %d,%d %dx%d  buttons=%d", g_barR.left, g_barR.top,
      g_barR.right - g_barR.left, g_barR.bottom - g_barR.top, g_btnCount);
    CK(g_btnCount == 11, "toolbar has 11 buttons");

    g_nAnnot = 0;
    ZeroMemory(&g_annot[0], sizeof(Annot));
    g_annot[0].type = A_RECT;
    SetRect(&g_annot[0].r, 200, 200, 500, 450);
    g_annot[0].color = 0xFFE8453C;
    g_annot[0].w = 3;
    g_nAnnot = 1;

    CK(hit_annot(300, 300) == 0, "hit_annot: inside rect");
    CK(hit_annot(205, 205) == 0, "hit_annot: on border");
    CK(hit_annot(700, 650) == -1, "hit_annot: empty area");

    HBITMAP bm = 0; HDC dc = 0; int rw = 0, rh = 0;
    BOOL okR = render_result(&bm, &dc, &rw, &rh);
    CK(okR, "render_result");
    T("        rendered %d x %d (selection 800 x 600)", rw, rh);
    CK(rw == 800 && rh == 600, "render size matches selection");

    {
        WCHAR png[MAX_PATH];
        GetModuleFileNameW(0, png, MAX_PATH);
        WCHAR* d2 = wcsrchr(png, L'.');
        if (d2) *d2 = 0;
        wcscat(png, L"_selftest.png");
        void* img = 0;
        BOOL okSave = FALSE;
        if (pCreateBmpFromHBITMAP(bm, 0, &img) == 0 && img) {
            okSave = (pSaveImageToFile(img, png, &CLSID_PNG, 0) == 0);
            pDisposeImage(img);
        }
        CK(okSave, "save PNG via GDI+");
        long sz = 0;
        FILE* pf = _wfopen(png, L"rb");
        if (pf) { fseek(pf, 0, SEEK_END); sz = ftell(pf); fclose(pf); }
        T("        png bytes = %ld", sz);
        CK(sz > 1000, "png file not empty");
    }

    copy_clipboard();
    if (OpenClipboard(g_hwnd)) {
        CK(IsClipboardFormatAvailable(CF_DIB) != 0, "clipboard has CF_DIB");
        CK(IsClipboardFormatAvailable(CF_BITMAP) != 0, "clipboard has CF_BITMAP");
        HANDLE h = GetClipboardData(CF_DIB);
        if (h) {
            BITMAPINFOHEADER* bi = (BITMAPINFOHEADER*)GlobalLock(h);
            if (bi) {
                T("        DIB %d x %d, %d bpp, height=%d",
                  (int)bi->biWidth, (int)bi->biHeight, (int)bi->biBitCount, (int)bi->biHeight);
                CK(bi->biBitCount == 24, "DIB bitcount == 24");
                CK(bi->biHeight > 0, "DIB is bottom-up");
                CK((int)bi->biWidth == 800, "DIB width matches");
                GlobalUnlock(h);
            }
        }
        EmptyClipboard();
        CloseClipboard();
    } else {
        CK(0, "open clipboard");
    }

    g_selAnnot = 0;
    delete_selected_annot();
    CK(g_nAnnot == 0, "delete selected annot");

    T("=== %d passed, %d failed ===", pass, fail);
#undef T
#undef CK
    fclose(f);
}

int WINAPI wWinMain(HINSTANCE hi, HINSTANCE hp, LPWSTR cmd, int show) {
    g_inst = hi;

    SetProcessDPIAware();
    if (!load_gdiplus()) return 1;

    {
        HDC dc = GetDC(0);
        g_uiScale = GetDeviceCaps(dc, LOGPIXELSX) / 96;
        ReleaseDC(0, dc);
        if (g_uiScale < 1) g_uiScale = 1;
        g_uiFont = CreateFontW(-12 * g_uiScale, 0, 0, 0, FW_NORMAL, 0, 0, 0,
                               DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, 0,
                               L"Microsoft YaHei");
    }
    init_ini_path();
    load_config();

    g_icon = make_icon();

    WNDCLASSEXW wc;
    ZeroMemory(&wc, sizeof(wc));
    wc.cbSize = sizeof(wc);
    wc.style = CS_HREDRAW | CS_VREDRAW | CS_DBLCLKS;
    wc.lpfnWndProc = WndProc;
    wc.hInstance = hi;
    wc.hCursor = LoadCursorW(0, IDC_CROSS);
    wc.lpszClassName = L"QingJieLite";
    RegisterClassExW(&wc);

    HWND h = CreateWindowExW(WS_EX_TOPMOST | WS_EX_TOOLWINDOW,
        L"QingJieLite", APP_NAME, WS_POPUP,
        0, 0, 100, 100, 0, 0, hi, 0);
    if (!h) return 1;

    if (wcsstr(GetCommandLineW(), L"--selftest")) {
        run_selftest();
        return 0;
    }

    g_penW = 3;
    apply_hotkey();

    if (g_startCap) {
        begin_capture();
    } else {
        WCHAR msg[192], warn[192];
        int hi = g_effHotkey;
        if (hi < 0 || hi >= HOTKEY_COUNT) hi = g_hotkeyIdx;
        if (hi < 0 || hi >= HOTKEY_COUNT) hi = 0;
        if (g_hotkeyShifted)
            wsprintfW(msg, L"微信在运行，已让出 Alt+A，改用 %s 截图", HOTKEYS[hi].name);
        else
            wsprintfW(msg, L"按 %s 截图 · 右键托盘图标可打开设置", HOTKEYS[hi].name);
        tray_notify(APP_NAME L" 已就绪", msg,
                    g_hotkeyRegistered ? NIIF_INFO : NIIF_WARNING);
        if (!g_hotkeyRegistered) {
            wsprintfW(warn, L"热键 %s 注册失败（可能被其他程序占用），请右键托盘→设置 换一个",
                      HOTKEYS[hi].name);
            tray_notify(L"热键不可用", warn, NIIF_WARNING);
        }
    }

    MSG msg;
    while (GetMessageW(&msg, 0, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }
    return 0;
}
