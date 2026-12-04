/* ===========================================================
   DE 03: QUAN LY HANG HOA CUA HANG TAP HOA (Win32 GUI App)
   Tuong thich Dev-C++ (chay truc tiep F11 khong can cau hinh)
   =========================================================== */
#ifndef UNICODE
#define UNICODE
#endif
#ifndef _UNICODE
#define _UNICODE
#endif
#define _WIN32_IE 0x0600

#include <windows.h>
#include <commctrl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>

#define MAX 100

/* Thong tin 1 mat hang trong cua hang */
typedef struct {
    wchar_t maHang[16];
    wchar_t tenHang[48];
    wchar_t donVi[16];
    long long giaNhap;
    long long giaBan;
    int soLuongTon;
    int daBan;
} MatHang;

/* Du lieu cua hang */
static MatHang g_ds[MAX];
static int g_n = 0;

/* Control IDs */
enum {
    ID_LISTVIEW = 101,
    ID_TAB_THEM = 201,
    ID_TAB_NHAP = 202,
    ID_TAB_BAN  = 203,
    ID_TAB_SX   = 204,

    ID_EDIT_MA    = 301,
    ID_EDIT_TEN   = 302,
    ID_EDIT_DVT   = 303,
    ID_EDIT_GN    = 304,
    ID_EDIT_GB    = 305,
    ID_EDIT_SL    = 306,
    ID_COMBO_SX   = 307,
    ID_BTN_SUBMIT = 308
};

/* Dynamic DLL function pointers (de Dev-C++ bien dich 1 file khong can -lgdi32 -lcomctl32) */
typedef BOOL (WINAPI *PFN_InitCommonControlsEx)(const INITCOMMONCONTROLSEX *);
typedef HBRUSH (WINAPI *PFN_CreateSolidBrush)(COLORREF);
typedef HFONT (WINAPI *PFN_CreateFontW)(int,int,int,int,int,DWORD,DWORD,DWORD,DWORD,DWORD,DWORD,DWORD,DWORD,LPCWSTR);
typedef BOOL (WINAPI *PFN_DeleteObject)(HGDIOBJ);
typedef int (WINAPI *PFN_SetBkMode)(HDC,int);
typedef COLORREF (WINAPI *PFN_SetTextColor)(HDC,COLORREF);

static PFN_CreateSolidBrush pCreateSolidBrush = NULL;
static PFN_CreateFontW      pCreateFontW      = NULL;
static PFN_DeleteObject     pDeleteObject     = NULL;
static PFN_SetBkMode        pSetBkMode        = NULL;
static PFN_SetTextColor     pSetTextColor     = NULL;

static void initDynamicAPIs(void) {
    HMODULE hComctl = LoadLibraryW(L"comctl32.dll");
    if (hComctl) {
        PFN_InitCommonControlsEx pInit = (PFN_InitCommonControlsEx)(void *)GetProcAddress(hComctl, "InitCommonControlsEx");
        if (pInit) {
            INITCOMMONCONTROLSEX icc;
            icc.dwSize = sizeof(icc);
            icc.dwICC = ICC_LISTVIEW_CLASSES | ICC_STANDARD_CLASSES;
            pInit(&icc);
        }
    }
    HMODULE hGdi = LoadLibraryW(L"gdi32.dll");
    if (hGdi) {
        pCreateSolidBrush = (PFN_CreateSolidBrush)(void *)GetProcAddress(hGdi, "CreateSolidBrush");
        pCreateFontW      = (PFN_CreateFontW)(void *)GetProcAddress(hGdi, "CreateFontW");
        pDeleteObject     = (PFN_DeleteObject)(void *)GetProcAddress(hGdi, "DeleteObject");
        pSetBkMode        = (PFN_SetBkMode)(void *)GetProcAddress(hGdi, "SetBkMode");
        pSetTextColor     = (PFN_SetTextColor)(void *)GetProcAddress(hGdi, "SetTextColor");
    }
}

/* Global handles */
static HWND g_hWnd = NULL;
static HWND g_hList = NULL;
static HWND g_hStatTon = NULL, g_hStatLoi = NULL, g_hStatSapHet = NULL;
static HWND g_hStatus = NULL;
static HWND g_hTabBtns[4];
static HWND g_hLblMa, g_hLblTen, g_hLblDvt, g_hLblGn, g_hLblGb, g_hLblSl, g_hLblSx;
static HWND g_hEditMa, g_hEditTen, g_hEditDvt, g_hEditGn, g_hEditGb, g_hEditSl, g_hComboSx;
static HWND g_hBtnSubmit;

static HFONT g_hFont = NULL;
static HFONT g_hFontBold = NULL;
static HFONT g_hFontTitle = NULL;
static HBRUSH g_hBgBrush = NULL;

static int g_mode = 0; /* 0: Them, 1: Nhap them, 2: Ban hang, 3: Sap xep */
static COLORREF g_statusColor = RGB(30, 142, 90);

/* ------------------- Core C Logic (DE 03) ------------------- */

MatHang *timMatHang(MatHang ds[], int n, const wchar_t *ma) {
    for (int i = 0; i < n; i++) {
        if (wcscmp(ds[i].maHang, ma) == 0) return &ds[i];
    }
    return NULL;
}

void formatTien(long long so, wchar_t *out, size_t outCap) {
    wchar_t raw[48];
    _snwprintf(raw, 48, L"%lld", so);
    int len = (int)wcslen(raw);
    int start = (raw[0] == L'-') ? 1 : 0;
    int pos = 0;
    if (start && pos < (int)outCap - 1) out[pos++] = L'-';
    for (int i = start; i < len && pos < (int)outCap - 2; i++) {
        out[pos++] = raw[i];
        if ((len - 1 - i) % 3 == 0 && i != len - 1 && pos < (int)outCap - 2) {
            out[pos++] = L'.';
        }
    }
    out[pos] = L'\0';
}

int banHang(MatHang *mh, int soLuong) {
    if (soLuong <= 0 || soLuong > mh->soLuongTon) return 0;
    mh->soLuongTon -= soLuong;
    mh->daBan += soLuong;
    return 1;
}

void swapMatHang(MatHang *a, MatHang *b) {
    MatHang t = *a;
    *a = *b;
    *b = t;
}

void sapXepTen(MatHang ds[], int n) {
    for (int i = 0; i < n - 1; i++) {
        for (int j = 0; j < n - 1 - i; j++) {
            if (_wcsicmp(ds[j].tenHang, ds[j + 1].tenHang) > 0) {
                swapMatHang(&ds[j], &ds[j + 1]);
            }
        }
    }
}

void sapXepBan(MatHang ds[], int n) {
    for (int i = 0; i < n - 1; i++) {
        for (int j = 0; j < n - 1 - i; j++) {
            if (ds[j].daBan < ds[j + 1].daBan) {
                swapMatHang(&ds[j], &ds[j + 1]);
            }
        }
    }
}

/* ------------------- UI Helpers ------------------- */

static void setStatus(const wchar_t *msg, int isOk) {
    g_statusColor = isOk ? RGB(30, 142, 90) : RGB(197, 34, 31);
    SetWindowTextW(g_hStatus, msg);
    InvalidateRect(g_hStatus, NULL, TRUE);
}

static void refreshTableAndStats(void) {
    ListView_DeleteAllItems(g_hList);

    long long tonKho = 0, loiNhuan = 0;
    wchar_t sapHetBuf[256] = L"S\u1eafp h\u1ebft (<5): ";
    int sapHetCount = 0;

    for (int i = 0; i < g_n; i++) {
        MatHang *m = &g_ds[i];
        tonKho += (long long)m->soLuongTon * m->giaNhap;
        loiNhuan += (long long)m->daBan * (m->giaBan - m->giaNhap);

        if (m->soLuongTon < 5) {
            if (sapHetCount > 0 && wcslen(sapHetBuf) < 220) wcscat(sapHetBuf, L", ");
            if (wcslen(sapHetBuf) < 220) {
                wchar_t itemTxt[64];
                _snwprintf(itemTxt, 64, L"%ls (%d)", m->tenHang, m->soLuongTon);
                wcsncat(sapHetBuf, itemTxt, 250 - wcslen(sapHetBuf));
            }
            sapHetCount++;
        }

        LVITEMW lvi;
        ZeroMemory(&lvi, sizeof(lvi));
        lvi.mask = LVIF_TEXT | LVIF_PARAM;
        lvi.iItem = i;
        lvi.pszText = m->maHang;
        lvi.lParam = (LPARAM)i;
        ListView_InsertItem(g_hList, &lvi);

        wchar_t buf[48];
        ListView_SetItemText(g_hList, i, 1, m->tenHang);
        ListView_SetItemText(g_hList, i, 2, m->donVi);

        formatTien(m->giaNhap, buf, 48);
        ListView_SetItemText(g_hList, i, 3, buf);

        formatTien(m->giaBan, buf, 48);
        ListView_SetItemText(g_hList, i, 4, buf);

        _snwprintf(buf, 48, L"%d", m->soLuongTon);
        ListView_SetItemText(g_hList, i, 5, buf);

        _snwprintf(buf, 48, L"%d", m->daBan);
        ListView_SetItemText(g_hList, i, 6, buf);
    }

    if (sapHetCount == 0) {
        wcscpy(sapHetBuf, L"S\u1eafp h\u1ebft (<5): Kh\u00f4ng c\u00f3");
    }

    wchar_t t1[48], t2[48], stat1[96], stat2[96];
    formatTien(tonKho, t1, 48);
    formatTien(loiNhuan, t2, 48);
    _snwprintf(stat1, 96, L"Gi\u00e1 tr\u1ecb t\u1ed3n kho: %ls \u0111", t1);
    _snwprintf(stat2, 96, L"L\u1ee3i nhu\u1eadn \u0111\u00e3 thu: %ls \u0111", t2);

    SetWindowTextW(g_hStatTon, stat1);
    SetWindowTextW(g_hStatLoi, stat2);
    SetWindowTextW(g_hStatSapHet, sapHetBuf);
}

static void switchMode(int mode) {
    g_mode = mode;

    int showThem = (mode == 0) ? SW_SHOW : SW_HIDE;
    int showMa   = (mode == 0 || mode == 1 || mode == 2) ? SW_SHOW : SW_HIDE;
    int showSl   = (mode == 0 || mode == 1 || mode == 2) ? SW_SHOW : SW_HIDE;
    int showSx   = (mode == 3) ? SW_SHOW : SW_HIDE;

    ShowWindow(g_hLblMa, showMa);
    ShowWindow(g_hEditMa, showMa);

    ShowWindow(g_hLblTen, showThem);
    ShowWindow(g_hEditTen, showThem);
    ShowWindow(g_hLblDvt, showThem);
    ShowWindow(g_hEditDvt, showThem);
    ShowWindow(g_hLblGn, showThem);
    ShowWindow(g_hEditGn, showThem);
    ShowWindow(g_hLblGb, showThem);
    ShowWindow(g_hEditGb, showThem);

    ShowWindow(g_hLblSl, showSl);
    ShowWindow(g_hEditSl, showSl);

    ShowWindow(g_hLblSx, showSx);
    ShowWindow(g_hComboSx, showSx);

    if (mode == 0) {
        SetWindowTextW(g_hLblSl, L"SL t\u1ed3n (>=0):");
        SetWindowTextW(g_hBtnSubmit, L"Th\u00eam m\u1eb7t h\u00e0ng");
    } else if (mode == 1) {
        SetWindowTextW(g_hLblSl, L"SL nh\u1eadp th\u00eam:");
        SetWindowTextW(g_hBtnSubmit, L"Nh\u1eadp th\u00eam v\u00e0o kho");
    } else if (mode == 2) {
        SetWindowTextW(g_hLblSl, L"SL mu\u1ed1n b\u00e1n:");
        SetWindowTextW(g_hBtnSubmit, L"X\u00e1c nh\u1eadn b\u00e1n h\u00e0ng");
    } else {
        SetWindowTextW(g_hBtnSubmit, L"Th\u1ef1c hi\u1ec7n s\u1eafp x\u1ebfp");
    }

    for (int i = 0; i < 4; i++) {
        SendMessageW(g_hTabBtns[i], BM_SETSTATE, (i == mode) ? TRUE : FALSE, 0);
    }
    setStatus(L"S\u1eb5n s\u00e0ng thao t\u00e1c.", 1);
}

static void trimSpaces(wchar_t *s) {
    int len = (int)wcslen(s);
    while (len > 0 && (s[len - 1] == L' ' || s[len - 1] == L'\t')) s[--len] = L'\0';
    int start = 0;
    while (s[start] == L' ' || s[start] == L'\t') start++;
    if (start > 0) memmove(s, s + start, (wcslen(s + start) + 1) * sizeof(wchar_t));
}

static void handleSubmit(void) {
    wchar_t ma[32] = L"", ten[64] = L"", dvt[32] = L"";
    wchar_t sGn[32] = L"", sGb[32] = L"", sSl[32] = L"";

    if (g_mode == 0) {
        if (g_n >= MAX) { setStatus(L"Danh s\u00e1ch \u0111\u00e3 \u0111\u1ea7y (t\u1ed1i \u0111a 100 m\u1eb7t h\u00e0ng)!", 0); return; }
        GetWindowTextW(g_hEditMa, ma, 16); trimSpaces(ma);
        GetWindowTextW(g_hEditTen, ten, 48); trimSpaces(ten);
        GetWindowTextW(g_hEditDvt, dvt, 16); trimSpaces(dvt);
        GetWindowTextW(g_hEditGn, sGn, 32);
        GetWindowTextW(g_hEditGb, sGb, 32);
        GetWindowTextW(g_hEditSl, sSl, 32);

        if (wcslen(ma) == 0 || wcslen(ten) == 0 || wcslen(dvt) == 0 ||
            wcslen(sGn) == 0 || wcslen(sGb) == 0 || wcslen(sSl) == 0) {
            setStatus(L"Vui l\u00f2ng nh\u1eadp \u0111\u1ea7y \u0111\u1ee7 t\u1ea5t c\u1ea3 c\u00e1c \u00f4!", 0);
            return;
        }
        if (timMatHang(g_ds, g_n, ma) != NULL) {
            setStatus(L"M\u00e3 h\u00e0ng \u0111\u00e3 t\u1ed3n t\u1ea1i! Vui l\u00f2ng ch\u1ecdn m\u00e3 kh\u00e1c.", 0);
            return;
        }
        long long gn = wcstoll(sGn, NULL, 10);
        long long gb = wcstoll(sGb, NULL, 10);
        int sl = (int)wcstol(sSl, NULL, 10);
        if (gn <= 0) { setStatus(L"Gi\u00e1 nh\u1eadp ph\u1ea3i > 0!", 0); return; }
        if (gb <= gn) { setStatus(L"Gi\u00e1 b\u00e1n ph\u1ea3i cao h\u01a1n gi\u00e1 nh\u1eadp!", 0); return; }
        if (sl < 0) { setStatus(L"S\u1ed1 l\u01b0\u1ee3ng t\u1ed3n ph\u1ea3i >= 0!", 0); return; }

        MatHang m;
        ZeroMemory(&m, sizeof(m));
        wcsncpy(m.maHang, ma, 15);
        wcsncpy(m.tenHang, ten, 47);
        wcsncpy(m.donVi, dvt, 15);
        m.giaNhap = gn;
        m.giaBan = gb;
        m.soLuongTon = sl;
        m.daBan = 0;
        g_ds[g_n++] = m;

        SetWindowTextW(g_hEditMa, L"");
        SetWindowTextW(g_hEditTen, L"");
        SetWindowTextW(g_hEditDvt, L"");
        SetWindowTextW(g_hEditGn, L"");
        SetWindowTextW(g_hEditGb, L"");
        SetWindowTextW(g_hEditSl, L"");

        refreshTableAndStats();
        wchar_t msg[128];
        _snwprintf(msg, 128, L"[OK] \u0110\u00e3 th\u00eam m\u1eb7t h\u00e0ng \"%ls\" (%ls).", m.tenHang, m.maHang);
        setStatus(msg, 1);
    } else if (g_mode == 1) {
        GetWindowTextW(g_hEditMa, ma, 16); trimSpaces(ma);
        GetWindowTextW(g_hEditSl, sSl, 32);
        MatHang *m = timMatHang(g_ds, g_n, ma);
        if (!m) { setStatus(L"Kh\u00f4ng t\u00ecm th\u1ea5y m\u00e3 h\u00e0ng!", 0); return; }
        int sl = (int)wcstol(sSl, NULL, 10);
        if (sl <= 0) { setStatus(L"S\u1ed1 l\u01b0\u1ee3ng nh\u1eadp th\u00eam ph\u1ea3i > 0!", 0); return; }
        m->soLuongTon += sl;
        SetWindowTextW(g_hEditSl, L"");
        refreshTableAndStats();
        wchar_t msg[128];
        _snwprintf(msg, 128, L"[OK] \u0110\u00e3 nh\u1eadp th\u00eam %d %ls \"%ls\". T\u1ed3n kho m\u1edbi: %d.",
                   sl, m->donVi, m->tenHang, m->soLuongTon);
        setStatus(msg, 1);
    } else if (g_mode == 2) {
        GetWindowTextW(g_hEditMa, ma, 16); trimSpaces(ma);
        GetWindowTextW(g_hEditSl, sSl, 32);
        MatHang *m = timMatHang(g_ds, g_n, ma);
        if (!m) { setStatus(L"Kh\u00f4ng t\u00ecm th\u1ea5y m\u00e3 h\u00e0ng!", 0); return; }
        int sl = (int)wcstol(sSl, NULL, 10);
        if (sl <= 0) { setStatus(L"S\u1ed1 l\u01b0\u1ee3ng b\u00e1n ph\u1ea3i > 0!", 0); return; }
        if (banHang(m, sl)) {
            SetWindowTextW(g_hEditSl, L"");
            refreshTableAndStats();
            wchar_t tien[48], msg[128];
            formatTien((long long)sl * m->giaBan, tien, 48);
            _snwprintf(msg, 128, L"[OK] \u0110\u00e3 b\u00e1n %d %ls \"%ls\". Kh\u00e1ch tr\u1ea3: %ls \u0111",
                       sl, m->donVi, m->tenHang, tien);
            setStatus(msg, 1);
        } else {
            wchar_t msg[128];
            _snwprintf(msg, 128, L"Kh\u00f4ng \u0111\u1ee7 h\u00e0ng! \"%ls\" ch\u1ec9 c\u00f2n %d %ls.",
                       m->tenHang, m->soLuongTon, m->donVi);
            setStatus(msg, 0);
        }
    } else if (g_mode == 3) {
        int sel = (int)SendMessageW(g_hComboSx, CB_GETCURSEL, 0, 0);
        if (sel == 0) {
            sapXepTen(g_ds, g_n);
            setStatus(L"[OK] \u0110\u00e3 s\u1eafp x\u1ebfp danh s\u00e1ch theo t\u00ean (A\u2013Z).", 1);
        } else {
            sapXepBan(g_ds, g_n);
            setStatus(L"[OK] \u0110\u00e3 s\u1eafp x\u1ebfp danh s\u00e1ch theo s\u1ed1 l\u01b0\u1ee3ng b\u00e1n gi\u1ea3m d\u1ea7n.", 1);
        }
        refreshTableAndStats();
    }
}

static void initColumns(HWND hList) {
    const wchar_t *cols[] = {
        L"M\u00e3",
        L"T\u00ean h\u00e0ng",
        L"\u0110VT",
        L"Gi\u00e1 nh\u1eadp",
        L"Gi\u00e1 b\u00e1n",
        L"T\u1ed3n",
        L"\u0110\u00e3 b\u00e1n"
    };
    int widths[] = { 75, 210, 75, 110, 110, 75, 75 };
    int fmts[]   = { LVCFMT_LEFT, LVCFMT_LEFT, LVCFMT_CENTER, LVCFMT_RIGHT, LVCFMT_RIGHT, LVCFMT_RIGHT, LVCFMT_RIGHT };

    for (int i = 0; i < 7; i++) {
        LVCOLUMNW lvc;
        ZeroMemory(&lvc, sizeof(lvc));
        lvc.mask = LVCF_TEXT | LVCF_WIDTH | LVCF_FMT;
        lvc.fmt = fmts[i];
        lvc.cx = widths[i];
        lvc.pszText = (LPWSTR)cols[i];
        ListView_InsertColumn(hList, i, &lvc);
    }
}

static HWND makeChild(const wchar_t *cls, const wchar_t *txt, DWORD style,
                      int x, int y, int w, int h, int id, HFONT font) {
    HWND hw = CreateWindowExW(0, cls, txt, WS_CHILD | WS_VISIBLE | style,
                              x, y, w, h, g_hWnd, (HMENU)(INT_PTR)id, GetModuleHandle(NULL), NULL);
    if (font) SendMessageW(hw, WM_SETFONT, (WPARAM)font, TRUE);
    return hw;
}

static LRESULT CALLBACK WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
    case WM_CREATE: {
        g_hWnd = hWnd;
        if (pCreateSolidBrush) g_hBgBrush = pCreateSolidBrush(RGB(242, 245, 250));
        if (pCreateFontW) {
            g_hFont = pCreateFontW(-15, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
                                   DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                                   CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_SWISS, L"Segoe UI");
            g_hFontBold = pCreateFontW(-15, 0, 0, 0, FW_SEMIBOLD, FALSE, FALSE, FALSE,
                                       DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                                       CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_SWISS, L"Segoe UI");
            g_hFontTitle = pCreateFontW(-22, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
                                        DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                                        CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_SWISS, L"Segoe UI");
        }

        /* Header */
        makeChild(L"STATIC", L"QU\u1ea2N L\u00dd C\u1eecA H\u00c0NG T\u1ea0P H\u00d3A (B\u1ea3n Desktop)", SS_LEFT, 20, 14, 580, 30, 0, g_hFontTitle);
        g_hStatTon = makeChild(L"STATIC", L"Gi\u00e1 tr\u1ecb t\u1ed3n kho: 0 \u0111", SS_LEFT, 20, 50, 320, 22, 0, g_hFontBold);
        g_hStatLoi = makeChild(L"STATIC", L"L\u1ee3i nhu\u1eadn \u0111\u00e3 thu: 0 \u0111", SS_LEFT, 360, 50, 380, 22, 0, g_hFontBold);
        g_hStatSapHet = makeChild(L"STATIC", L"S\u1eafp h\u1ebft (<5): Kh\u00f4ng c\u00f3", SS_LEFT, 20, 74, 740, 20, 0, g_hFont);

        /* ListView */
        g_hList = CreateWindowExW(WS_EX_CLIENTEDGE, WC_LISTVIEWW, L"",
                                  WS_CHILD | WS_VISIBLE | LVS_REPORT | LVS_SINGLESEL | LVS_SHOWSELALWAYS,
                                  20, 102, 745, 230, hWnd, (HMENU)ID_LISTVIEW, GetModuleHandle(NULL), NULL);
        if (g_hFont) SendMessageW(g_hList, WM_SETFONT, (WPARAM)g_hFont, TRUE);
        ListView_SetExtendedListViewStyle(g_hList, LVS_EX_FULLROWSELECT | LVS_EX_GRIDLINES | LVS_EX_DOUBLEBUFFER);
        initColumns(g_hList);

        /* Mode buttons */
        g_hTabBtns[0] = makeChild(L"BUTTON", L"1. Th\u00eam h\u00e0ng m\u1edbi",  BS_PUSHBUTTON, 20,  346, 178, 34, ID_TAB_THEM, g_hFontBold);
        g_hTabBtns[1] = makeChild(L"BUTTON", L"2. Nh\u1eadp th\u00eam kho", BS_PUSHBUTTON, 209, 346, 178, 34, ID_TAB_NHAP, g_hFontBold);
        g_hTabBtns[2] = makeChild(L"BUTTON", L"3. B\u00e1n h\u00e0ng",        BS_PUSHBUTTON, 398, 346, 178, 34, ID_TAB_BAN,  g_hFontBold);
        g_hTabBtns[3] = makeChild(L"BUTTON", L"4. S\u1eafp x\u1ebfp",         BS_PUSHBUTTON, 587, 346, 178, 34, ID_TAB_SX,   g_hFontBold);

        /* Form fields */
        int y1 = 396, y2 = 434, y3 = 472;
        g_hLblMa  = makeChild(L"STATIC", L"M\u00e3 h\u00e0ng:", 0, 20, y1 + 4, 85, 22, 0, g_hFont);
        g_hEditMa = makeChild(L"EDIT", L"", WS_BORDER | WS_TABSTOP | ES_AUTOHSCROLL, 110, y1, 140, 26, ID_EDIT_MA, g_hFont);

        g_hLblTen  = makeChild(L"STATIC", L"T\u00ean h\u00e0ng:", 0, 270, y1 + 4, 85, 22, 0, g_hFont);
        g_hEditTen = makeChild(L"EDIT", L"", WS_BORDER | WS_TABSTOP | ES_AUTOHSCROLL, 360, y1, 220, 26, ID_EDIT_TEN, g_hFont);

        g_hLblDvt  = makeChild(L"STATIC", L"\u0110VT:", 0, 595, y1 + 4, 45, 22, 0, g_hFont);
        g_hEditDvt = makeChild(L"EDIT", L"", WS_BORDER | WS_TABSTOP | ES_AUTOHSCROLL, 645, y1, 120, 26, ID_EDIT_DVT, g_hFont);

        g_hLblGn  = makeChild(L"STATIC", L"Gi\u00e1 nh\u1eadp:", 0, 20, y2 + 4, 85, 22, 0, g_hFont);
        g_hEditGn = makeChild(L"EDIT", L"", WS_BORDER | WS_TABSTOP | ES_NUMBER | ES_AUTOHSCROLL, 110, y2, 140, 26, ID_EDIT_GN, g_hFont);

        g_hLblGb  = makeChild(L"STATIC", L"Gi\u00e1 b\u00e1n:", 0, 270, y2 + 4, 85, 22, 0, g_hFont);
        g_hEditGb = makeChild(L"EDIT", L"", WS_BORDER | WS_TABSTOP | ES_NUMBER | ES_AUTOHSCROLL, 360, y2, 140, 26, ID_EDIT_GB, g_hFont);

        g_hLblSl  = makeChild(L"STATIC", L"SL t\u1ed3n (>=0):", 0, 515, y2 + 4, 115, 22, 0, g_hFont);
        g_hEditSl = makeChild(L"EDIT", L"", WS_BORDER | WS_TABSTOP | ES_NUMBER | ES_AUTOHSCROLL, 635, y2, 130, 26, ID_EDIT_SL, g_hFont);

        g_hLblSx   = makeChild(L"STATIC", L"Ki\u1ec3u s\u1eafp x\u1ebfp:", 0, 20, y1 + 4, 110, 22, 0, g_hFont);
        g_hComboSx = CreateWindowExW(0, L"COMBOBOX", L"", WS_CHILD | CBS_DROPDOWNLIST | WS_TABSTOP,
                                     135, y1, 280, 120, hWnd, (HMENU)ID_COMBO_SX, GetModuleHandle(NULL), NULL);
        if (g_hFont) SendMessageW(g_hComboSx, WM_SETFONT, (WPARAM)g_hFont, TRUE);
        SendMessageW(g_hComboSx, CB_ADDSTRING, 0, (LPARAM)L"Theo t\u00ean h\u00e0ng (A\u2013Z)");
        SendMessageW(g_hComboSx, CB_ADDSTRING, 0, (LPARAM)L"Theo s\u1ed1 l\u01b0\u1ee3ng \u0111\u00e3 b\u00e1n (gi\u1ea3m d\u1ea7n)");
        SendMessageW(g_hComboSx, CB_SETCURSEL, 0, 0);

        g_hBtnSubmit = makeChild(L"BUTTON", L"Th\u00eam m\u1eb7t h\u00e0ng", BS_DEFPUSHBUTTON | WS_TABSTOP,
                                 20, y3, 220, 34, ID_BTN_SUBMIT, g_hFontBold);

        g_hStatus = makeChild(L"STATIC", L"M\u1eb9o: Nh\u1ea5p v\u00e0o m\u1ed9t d\u00f2ng trong b\u1ea3ng \u0111\u1ec3 \u0111i\u1ec1n nhanh M\u00e3 h\u00e0ng.",
                              SS_LEFT, 255, y3 + 8, 510, 24, 0, g_hFontBold);

        /* Sample item matching the online demo */
        wcscpy(g_ds[0].maHang, L"MH01");
        wcscpy(g_ds[0].tenHang, L"M\u00ec H\u1ea3o H\u1ea3o");
        wcscpy(g_ds[0].donVi, L"G\u00f3i");
        g_ds[0].giaNhap = 3500;
        g_ds[0].giaBan = 4500;
        g_ds[0].soLuongTon = 100;
        g_ds[0].daBan = 0;
        g_n = 1;

        refreshTableAndStats();
        switchMode(0);
        return 0;
    }

    case WM_CTLCOLORSTATIC: {
        HDC hdc = (HDC)wParam;
        HWND hCtrl = (HWND)lParam;
        if (pSetBkMode) pSetBkMode(hdc, TRANSPARENT);
        if (pSetTextColor) {
            if (hCtrl == g_hStatus) {
                pSetTextColor(hdc, g_statusColor);
            } else if (hCtrl == g_hStatTon || hCtrl == g_hStatLoi) {
                pSetTextColor(hdc, RGB(27, 42, 74));
            } else {
                pSetTextColor(hdc, RGB(28, 34, 43));
            }
        }
        if (g_hBgBrush) return (LRESULT)g_hBgBrush;
        break;
    }

    case WM_NOTIFY: {
        LPNMHDR nmh = (LPNMHDR)lParam;
        if (nmh->idFrom == ID_LISTVIEW) {
            if (nmh->code == NM_CLICK) {
                LPNMITEMACTIVATE pia = (LPNMITEMACTIVATE)lParam;
                if (pia->iItem >= 0 && pia->iItem < g_n) {
                    SetWindowTextW(g_hEditMa, g_ds[pia->iItem].maHang);
                }
            } else if (nmh->code == NM_CUSTOMDRAW) {
                LPNMLVCUSTOMDRAW cd = (LPNMLVCUSTOMDRAW)lParam;
                if (cd->nmcd.dwDrawStage == CDDS_PREPAINT) {
                    return CDRF_NOTIFYITEMDRAW;
                }
                if (cd->nmcd.dwDrawStage == CDDS_ITEMPREPAINT) {
                    int idx = (int)cd->nmcd.dwItemSpec;
                    if (idx >= 0 && idx < g_n && g_ds[idx].soLuongTon < 5) {
                        cd->clrText = RGB(197, 34, 31);
                    }
                    return CDRF_DODEFAULT;
                }
            }
        }
        break;
    }

    case WM_COMMAND: {
        int id = LOWORD(wParam);
        if (id == ID_TAB_THEM) switchMode(0);
        else if (id == ID_TAB_NHAP) switchMode(1);
        else if (id == ID_TAB_BAN)  switchMode(2);
        else if (id == ID_TAB_SX)   switchMode(3);
        else if (id == ID_BTN_SUBMIT) handleSubmit();
        return 0;
    }

    case WM_DESTROY:
        if (pDeleteObject) {
            if (g_hFont) pDeleteObject(g_hFont);
            if (g_hFontBold) pDeleteObject(g_hFontBold);
            if (g_hFontTitle) pDeleteObject(g_hFontTitle);
            if (g_hBgBrush) pDeleteObject(g_hBgBrush);
        }
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(hWnd, msg, wParam, lParam);
}

int main(void) {
    /* An cua so console neu duoc bien dich tu Dev-C++ khong co -mwindows */
    HWND hCon = GetConsoleWindow();
    if (hCon) ShowWindow(hCon, SW_HIDE);

    initDynamicAPIs();

    HINSTANCE hInst = GetModuleHandleW(NULL);
    WNDCLASSEXW wc;
    ZeroMemory(&wc, sizeof(wc));
    wc.cbSize = sizeof(wc);
    wc.lpfnWndProc = WndProc;
    wc.hInstance = hInst;
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    wc.hIcon = LoadIcon(NULL, IDI_APPLICATION);
    wc.hbrBackground = pCreateSolidBrush ? pCreateSolidBrush(RGB(242, 245, 250)) : (HBRUSH)(COLOR_WINDOW + 1);
    wc.lpszClassName = L"QuanLyTapHoaWnd";
    RegisterClassExW(&wc);

    RECT rc = { 0, 0, 785, 525 };
    DWORD style = WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX;
    AdjustWindowRect(&rc, style, FALSE);

    int sw = GetSystemMetrics(SM_CXSCREEN);
    int sh = GetSystemMetrics(SM_CYSCREEN);
    int ww = rc.right - rc.left;
    int wh = rc.bottom - rc.top;

    HWND hWnd = CreateWindowExW(0, L"QuanLyTapHoaWnd",
                                L"Qu\u1ea3n l\u00fd c\u1eeda h\u00e0ng t\u1ea1p h\u00f3a - \u0110\u1ec1 03",
                                style, (sw - ww) / 2, (sh - wh) / 2, ww, wh,
                                NULL, NULL, hInst, NULL);
    ShowWindow(hWnd, SW_SHOWDEFAULT);
    UpdateWindow(hWnd);

    MSG msg;
    while (GetMessageW(&msg, NULL, 0, 0)) {
        if (!IsDialogMessageW(hWnd, &msg)) {
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        }
    }
    return (int)msg.wParam;
}
