// mfc_demo.cpp : 定义应用程序的入口点。
//

#include "framework.h"
#include "mfc_demo.h"
#include "FreeCell.h"
#include <commdlg.h>

#define MAX_LOADSTRING 100

#define CARD_WIDTH 71
#define CARD_HEIGHT 96
#define CARD_OVERLAP 20
#define FREECELL_X 20
#define FREECELL_Y 20
#define FOUNDATION_X (CARD_WIDTH * 5 + 60)
#define FOUNDATION_Y 20
#define COLUMN_X 20
#define COLUMN_Y (FREECELL_Y + CARD_HEIGHT + 40)

enum SelectionType {
    SEL_NONE,
    SEL_FREECELL,
    SEL_FOUNDATION,
    SEL_COLUMN
};

HINSTANCE hInst;
WCHAR szTitle[MAX_LOADSTRING];
WCHAR szWindowClass[MAX_LOADSTRING];

FreeCellGame* g_pGame = nullptr;
COLORREF g_bgColor = RGB(0, 128, 0);
HBITMAP g_hBmpBuffer = nullptr;
HDC g_hdcBuffer = nullptr;
int g_cxClient = 0;
int g_cyClient = 0;

SelectionType g_selType = SEL_NONE;
int g_selIndex = -1;
int g_selCardIndex = -1;

ATOM                MyRegisterClass(HINSTANCE hInstance);
BOOL                InitInstance(HINSTANCE, int);
LRESULT CALLBACK    WndProc(HWND, UINT, WPARAM, LPARAM);
INT_PTR CALLBACK    About(HWND, UINT, WPARAM, LPARAM);

void                PaintGame(HWND hWnd, HDC hdc);
void                DrawCard(HDC hdc, int x, int y, const Card& card, bool selected = false);
void                DrawEmptySlot(HDC hdc, int x, int y);
void                CreateBuffer(HWND hWnd);
void                DestroyBuffer();
bool                HitTestFreeCell(POINT pt, int& index);
bool                HitTestFoundation(POINT pt, int& index);
bool                HitTestColumn(POINT pt, int& colIndex, int& cardIndex);
void                HandleSelection(POINT pt);
void                HandleMove(POINT pt);
void                CheckGameWin(HWND hWnd);

int APIENTRY wWinMain(_In_ HINSTANCE hInstance,
                     _In_opt_ HINSTANCE hPrevInstance,
                     _In_ LPWSTR    lpCmdLine,
                     _In_ int       nCmdShow)
{
    UNREFERENCED_PARAMETER(hPrevInstance);
    UNREFERENCED_PARAMETER(lpCmdLine);

    LoadStringW(hInstance, IDS_APP_TITLE, szTitle, MAX_LOADSTRING);
    LoadStringW(hInstance, IDC_MFCDEMO, szWindowClass, MAX_LOADSTRING);
    MyRegisterClass(hInstance);

    g_pGame = new FreeCellGame();

    if (!InitInstance (hInstance, nCmdShow))
    {
        return FALSE;
    }

    HACCEL hAccelTable = LoadAccelerators(hInstance, MAKEINTRESOURCE(IDC_MFCDEMO));

    MSG msg;

    while (GetMessage(&msg, nullptr, 0, 0))
    {
        if (!TranslateAccelerator(msg.hwnd, hAccelTable, &msg))
        {
            TranslateMessage(&msg);
            DispatchMessage(&msg);
        }
    }

    DestroyBuffer();
    if (g_pGame != nullptr) {
        delete g_pGame;
        g_pGame = nullptr;
    }

    return (int) msg.wParam;
}

ATOM MyRegisterClass(HINSTANCE hInstance)
{
    WNDCLASSEXW wcex;

    wcex.cbSize = sizeof(WNDCLASSEX);

    wcex.style          = CS_HREDRAW | CS_VREDRAW;
    wcex.lpfnWndProc    = WndProc;
    wcex.cbClsExtra     = 0;
    wcex.cbWndExtra     = 0;
    wcex.hInstance      = hInstance;
    wcex.hIcon          = LoadIcon(hInstance, MAKEINTRESOURCE(IDI_MFCDEMO));
    wcex.hCursor        = LoadCursor(nullptr, IDC_ARROW);
    wcex.hbrBackground  = nullptr;
    wcex.lpszMenuName   = MAKEINTRESOURCEW(IDC_MFCDEMO);
    wcex.lpszClassName  = szWindowClass;
    wcex.hIconSm        = LoadIcon(wcex.hInstance, MAKEINTRESOURCE(IDI_SMALL));

    return RegisterClassExW(&wcex);
}

BOOL InitInstance(HINSTANCE hInstance, int nCmdShow)
{
   hInst = hInstance;

   HWND hWnd = CreateWindowW(szWindowClass, szTitle, WS_OVERLAPPEDWINDOW,
      100, 100, 800, 600, nullptr, nullptr, hInstance, nullptr);

   if (!hWnd)
   {
      return FALSE;
   }

   ShowWindow(hWnd, nCmdShow);
   UpdateWindow(hWnd);

   return TRUE;
}

void CreateBuffer(HWND hWnd)
{
    if (g_hdcBuffer != nullptr) {
        return;
    }

    RECT rc;
    GetClientRect(hWnd, &rc);
    g_cxClient = rc.right - rc.left;
    g_cyClient = rc.bottom - rc.top;

    HDC hdc = GetDC(hWnd);
    g_hdcBuffer = CreateCompatibleDC(hdc);
    g_hBmpBuffer = CreateCompatibleBitmap(hdc, g_cxClient, g_cyClient);
    SelectObject(g_hdcBuffer, g_hBmpBuffer);
    ReleaseDC(hWnd, hdc);
}

void DestroyBuffer()
{
    if (g_hdcBuffer != nullptr) {
        DeleteDC(g_hdcBuffer);
        g_hdcBuffer = nullptr;
    }
    if (g_hBmpBuffer != nullptr) {
        DeleteObject(g_hBmpBuffer);
        g_hBmpBuffer = nullptr;
    }
}

void DrawEmptySlot(HDC hdc, int x, int y)
{
    HBRUSH hBrush = CreateSolidBrush(g_bgColor);
    HPEN hPen = CreatePen(PS_DASH, 1, RGB(128, 128, 128));
    
    HBRUSH hOldBrush = (HBRUSH)SelectObject(hdc, hBrush);
    HPEN hOldPen = (HPEN)SelectObject(hdc, hPen);

    Rectangle(hdc, x, y, x + CARD_WIDTH, y + CARD_HEIGHT);

    SelectObject(hdc, hOldBrush);
    SelectObject(hdc, hOldPen);
    DeleteObject(hBrush);
    DeleteObject(hPen);
}

void DrawCard(HDC hdc, int x, int y, const Card& card, bool selected)
{
    HBRUSH hBrush = CreateSolidBrush(RGB(255, 255, 255));
    HPEN hPen;
    
    if (selected) {
        hPen = CreatePen(PS_SOLID, 2, RGB(255, 0, 0));
    }
    else {
        hPen = CreatePen(PS_SOLID, 1, RGB(0, 0, 0));
    }

    HBRUSH hOldBrush = (HBRUSH)SelectObject(hdc, hBrush);
    HPEN hOldPen = (HPEN)SelectObject(hdc, hPen);

    RoundRect(hdc, x, y, x + CARD_WIDTH, y + CARD_HEIGHT, 8, 8);

    COLORREF textColor = card.IsRed() ? RGB(255, 0, 0) : RGB(0, 0, 0);
    SetTextColor(hdc, textColor);
    SetBkMode(hdc, TRANSPARENT);

    WCHAR valueStr[16];
    const WCHAR* suitSymbol;

    switch (card.suit) {
    case SPADE:   suitSymbol = L"♠"; break;
    case HEART:   suitSymbol = L"♥"; break;
    case DIAMOND: suitSymbol = L"♦"; break;
    case CLUB:    suitSymbol = L"♣"; break;
    default:      suitSymbol = L"?"; break;
    }

    switch (card.value) {
    case ACE:   wcscpy_s(valueStr, L"A"); break;
    case TEN:   wcscpy_s(valueStr, L"10"); break;
    case JACK:  wcscpy_s(valueStr, L"J"); break;
    case QUEEN: wcscpy_s(valueStr, L"Q"); break;
    case KING:  wcscpy_s(valueStr, L"K"); break;
    default:
        valueStr[0] = (WCHAR)(L'0' + card.value);
        valueStr[1] = L'\0';
        break;
    }

    HFONT hFont = CreateFont(16, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
        DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
        DEFAULT_QUALITY, DEFAULT_PITCH | FF_SWISS, L"MS Sans Serif");
    HFONT hOldFont = (HFONT)SelectObject(hdc, hFont);

    TextOut(hdc, x + 5, y + 5, valueStr, (int)wcslen(valueStr));
    TextOut(hdc, x + 5, y + 22, suitSymbol, 1);

    SIZE sz;
    GetTextExtentPoint32(hdc, valueStr, (int)wcslen(valueStr), &sz);
    TextOut(hdc, x + CARD_WIDTH - 5 - sz.cx, y + CARD_HEIGHT - 22 - 16, valueStr, (int)wcslen(valueStr));
    TextOut(hdc, x + CARD_WIDTH - 5 - 10, y + CARD_HEIGHT - 5 - 16, suitSymbol, 1);

    HFONT hBigFont = CreateFont(36, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
        DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
        DEFAULT_QUALITY, DEFAULT_PITCH | FF_SWISS, L"MS Sans Serif");
    SelectObject(hdc, hBigFont);

    RECT centerRc = { x + 10, y + 30, x + CARD_WIDTH - 10, y + CARD_HEIGHT - 10 };
    DrawText(hdc, suitSymbol, 1, &centerRc, DT_CENTER | DT_VCENTER | DT_SINGLELINE);

    SelectObject(hdc, hOldFont);
    DeleteObject(hFont);
    DeleteObject(hBigFont);

    SelectObject(hdc, hOldBrush);
    SelectObject(hdc, hOldPen);
    DeleteObject(hBrush);
    DeleteObject(hPen);
}

void PaintGame(HWND hWnd, HDC hdc)
{
    if (g_hdcBuffer == nullptr) {
        CreateBuffer(hWnd);
    }

    RECT rc;
    GetClientRect(hWnd, &rc);

    HBRUSH hBgBrush = CreateSolidBrush(g_bgColor);
    FillRect(g_hdcBuffer, &rc, hBgBrush);
    DeleteObject(hBgBrush);

    if (g_pGame == nullptr || g_pGame->GetState() == GameState::NOT_STARTED) {
        SetTextColor(g_hdcBuffer, RGB(255, 255, 255));
        SetBkMode(g_hdcBuffer, TRANSPARENT);
        
        HFONT hFont = CreateFont(24, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
            DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
            DEFAULT_QUALITY, DEFAULT_PITCH | FF_SWISS, L"MS Sans Serif");
        HFONT hOldFont = (HFONT)SelectObject(g_hdcBuffer, hFont);

        const WCHAR* msg = L"选择 目录->开始 来开始游戏";
        SIZE sz;
        GetTextExtentPoint32(g_hdcBuffer, msg, (int)wcslen(msg), &sz);
        TextOut(g_hdcBuffer, (g_cxClient - sz.cx) / 2, (g_cyClient - sz.cy) / 2,
            msg, (int)wcslen(msg));

        SelectObject(g_hdcBuffer, hOldFont);
        DeleteObject(hFont);

        BitBlt(hdc, 0, 0, g_cxClient, g_cyClient, g_hdcBuffer, 0, 0, SRCCOPY);
        return;
    }

    for (int i = 0; i < 4; i++) {
        int x = FREECELL_X + i * (CARD_WIDTH + 10);
        int y = FREECELL_Y;
        Card* pCard = g_pGame->GetFreeCell(i);
        
        if (pCard == nullptr) {
            DrawEmptySlot(g_hdcBuffer, x, y);
        }
        else {
            bool selected = (g_selType == SEL_FREECELL && g_selIndex == i);
            DrawCard(g_hdcBuffer, x, y, *pCard, selected);
        }
    }

    for (int i = 0; i < 4; i++) {
        int x = FOUNDATION_X + i * (CARD_WIDTH + 10);
        int y = FOUNDATION_Y;
        Card* pCard = g_pGame->GetFoundation(i);
        
        if (pCard == nullptr) {
            DrawEmptySlot(g_hdcBuffer, x, y);
        }
        else {
            bool selected = (g_selType == SEL_FOUNDATION && g_selIndex == i);
            DrawCard(g_hdcBuffer, x, y, *pCard, selected);
        }
    }

    for (int col = 0; col < 8; col++) {
        const std::vector<Card>& column = g_pGame->GetColumn(col);
        int x = COLUMN_X + col * (CARD_WIDTH + 10);
        
        if (column.empty()) {
            DrawEmptySlot(g_hdcBuffer, x, COLUMN_Y);
        }
        else {
            for (size_t i = 0; i < column.size(); i++) {
                int y = COLUMN_Y + (int)i * CARD_OVERLAP;
                bool selected = false;
                if (g_selType == SEL_COLUMN && g_selIndex == col && i >= (size_t)g_selCardIndex) {
                    selected = true;
                }
                DrawCard(g_hdcBuffer, x, y, column[i], selected);
            }
        }
    }

    BitBlt(hdc, 0, 0, g_cxClient, g_cyClient, g_hdcBuffer, 0, 0, SRCCOPY);
}

bool HitTestFreeCell(POINT pt, int& index)
{
    for (int i = 0; i < 4; i++) {
        int x = FREECELL_X + i * (CARD_WIDTH + 10);
        int y = FREECELL_Y;
        
        if (pt.x >= x && pt.x <= x + CARD_WIDTH &&
            pt.y >= y && pt.y <= y + CARD_HEIGHT) {
            index = i;
            return true;
        }
    }
    return false;
}

bool HitTestFoundation(POINT pt, int& index)
{
    for (int i = 0; i < 4; i++) {
        int x = FOUNDATION_X + i * (CARD_WIDTH + 10);
        int y = FOUNDATION_Y;
        
        if (pt.x >= x && pt.x <= x + CARD_WIDTH &&
            pt.y >= y && pt.y <= y + CARD_HEIGHT) {
            index = i;
            return true;
        }
    }
    return false;
}

bool HitTestColumn(POINT pt, int& colIndex, int& cardIndex)
{
    for (int col = 0; col < 8; col++) {
        const std::vector<Card>& column = g_pGame->GetColumn(col);
        int x = COLUMN_X + col * (CARD_WIDTH + 10);
        
        if (pt.x >= x && pt.x <= x + CARD_WIDTH) {
            if (column.empty()) {
                if (pt.y >= COLUMN_Y && pt.y <= COLUMN_Y + CARD_HEIGHT) {
                    colIndex = col;
                    cardIndex = -1;
                    return true;
                }
            }
            else {
                for (int i = (int)column.size() - 1; i >= 0; i--) {
                    int y = COLUMN_Y + i * CARD_OVERLAP;
                    int yBottom = (i == (int)column.size() - 1) ? y + CARD_HEIGHT : y + CARD_OVERLAP;
                    
                    if (pt.y >= y && pt.y <= yBottom) {
                        colIndex = col;
                        cardIndex = i;
                        return true;
                    }
                }
            }
        }
    }
    return false;
}

void HandleSelection(POINT pt)
{
    if (g_pGame == nullptr || g_pGame->GetState() != GameState::PLAYING) {
        return;
    }

    int index;
    int colIdx, cardIdx;

    if (HitTestFreeCell(pt, index)) {
        Card* pCard = g_pGame->GetFreeCell(index);
        if (pCard != nullptr) {
            g_selType = SEL_FREECELL;
            g_selIndex = index;
            g_selCardIndex = -1;
        }
        return;
    }

    if (HitTestFoundation(pt, index)) {
        Card* pCard = g_pGame->GetFoundation(index);
        if (pCard != nullptr) {
            g_selType = SEL_FOUNDATION;
            g_selIndex = index;
            g_selCardIndex = -1;
        }
        return;
    }

    if (HitTestColumn(pt, colIdx, cardIdx)) {
        const std::vector<Card>& column = g_pGame->GetColumn(colIdx);
        if (!column.empty() && cardIdx >= 0) {
            g_selType = SEL_COLUMN;
            g_selIndex = colIdx;
            g_selCardIndex = cardIdx;
        }
        return;
    }

    g_selType = SEL_NONE;
    g_selIndex = -1;
    g_selCardIndex = -1;
}

void HandleMove(POINT pt)
{
    if (g_pGame == nullptr || g_pGame->GetState() != GameState::PLAYING) {
        return;
    }

    if (g_selType == SEL_NONE) {
        HandleSelection(pt);
        return;
    }

    int targetIndex;
    int targetCol, targetCard;
    bool moved = false;

    if (HitTestFreeCell(pt, targetIndex)) {
        if (g_selType == SEL_COLUMN) {
            moved = g_pGame->MoveFromColumnToFreeCell(g_selIndex, g_selCardIndex, targetIndex);
        }
        else if (g_selType == SEL_FOUNDATION) {
        }
    }
    else if (HitTestFoundation(pt, targetIndex)) {
        if (g_selType == SEL_COLUMN) {
            moved = g_pGame->MoveFromColumnToFoundation(g_selIndex, g_selCardIndex, targetIndex);
        }
        else if (g_selType == SEL_FREECELL) {
            moved = g_pGame->MoveFromFreeCellToFoundation(g_selIndex, targetIndex);
        }
    }
    else if (HitTestColumn(pt, targetCol, targetCard)) {
        if (g_selType == SEL_COLUMN) {
            moved = g_pGame->MoveFromColumnToColumn(g_selIndex, g_selCardIndex, targetCol);
        }
        else if (g_selType == SEL_FREECELL) {
            moved = g_pGame->MoveFromFreeCellToColumn(g_selIndex, targetCol);
        }
        else if (g_selType == SEL_FOUNDATION) {
            moved = g_pGame->MoveFromFoundationToColumn(g_selIndex, targetCol);
        }
    }

    if (moved) {
        g_pGame->AutoMoveToFoundation();
    }

    g_selType = SEL_NONE;
    g_selIndex = -1;
    g_selCardIndex = -1;
}

void CheckGameWin(HWND hWnd)
{
    if (g_pGame != nullptr && g_pGame->IsGameWon()) {
        MessageBox(hWnd, L"恭喜！你赢了！", L"游戏胜利", MB_ICONINFORMATION | MB_OK);
    }
}

LRESULT CALLBACK WndProc(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam)
{
    switch (message)
    {
    case WM_CREATE:
        CreateBuffer(hWnd);
        break;

    case WM_SIZE:
        DestroyBuffer();
        CreateBuffer(hWnd);
        InvalidateRect(hWnd, nullptr, FALSE);
        break;

    case WM_COMMAND:
        {
            int wmId = LOWORD(wParam);
            switch (wmId)
            {
            case IDM_ABOUT:
                DialogBox(hInst, MAKEINTRESOURCE(IDD_ABOUTBOX), hWnd, About);
                break;
            case IDM_EXIT:
                DestroyWindow(hWnd);
                break;
            case IDM_GAME_START:
                if (g_pGame != nullptr) {
                    g_pGame->NewGame();
                    g_selType = SEL_NONE;
                    g_selIndex = -1;
                    g_selCardIndex = -1;
                    InvalidateRect(hWnd, nullptr, FALSE);
                }
                break;
            case IDM_GAME_CONFIG:
                {
                    CHOOSECOLOR cc;
                    static COLORREF acrCustClr[16] = { 0 };

                    ZeroMemory(&cc, sizeof(cc));
                    cc.lStructSize = sizeof(cc);
                    cc.hwndOwner = hWnd;
                    cc.lpCustColors = (LPDWORD)acrCustClr;
                    cc.rgbResult = g_bgColor;
                    cc.Flags = CC_FULLOPEN | CC_RGBINIT;

                    if (ChooseColor(&cc) == TRUE) {
                        g_bgColor = cc.rgbResult;
                        InvalidateRect(hWnd, nullptr, FALSE);
                    }
                }
                break;
            default:
                return DefWindowProc(hWnd, message, wParam, lParam);
            }
        }
        break;

    case WM_LBUTTONDOWN:
        {
            POINT pt;
            pt.x = LOWORD(lParam);
            pt.y = HIWORD(lParam);
            HandleMove(pt);
            InvalidateRect(hWnd, nullptr, FALSE);
            CheckGameWin(hWnd);
        }
        break;

    case WM_RBUTTONDOWN:
        g_selType = SEL_NONE;
        g_selIndex = -1;
        g_selCardIndex = -1;
        InvalidateRect(hWnd, nullptr, FALSE);
        break;

    case WM_PAINT:
        {
            PAINTSTRUCT ps;
            HDC hdc = BeginPaint(hWnd, &ps);
            PaintGame(hWnd, hdc);
            EndPaint(hWnd, &ps);
        }
        break;

    case WM_ERASEBKGND:
        return 1;

    case WM_DESTROY:
        PostQuitMessage(0);
        break;

    default:
        return DefWindowProc(hWnd, message, wParam, lParam);
    }
    return 0;
}

INT_PTR CALLBACK About(HWND hDlg, UINT message, WPARAM wParam, LPARAM lParam)
{
    UNREFERENCED_PARAMETER(lParam);
    switch (message)
    {
    case WM_INITDIALOG:
        return (INT_PTR)TRUE;

    case WM_COMMAND:
        if (LOWORD(wParam) == IDOK || LOWORD(wParam) == IDCANCEL)
        {
            EndDialog(hDlg, LOWORD(wParam));
            return (INT_PTR)TRUE;
        }
        break;
    }
    return (INT_PTR)FALSE;
}
