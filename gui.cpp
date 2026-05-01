#define NICE_NO_CONSOLE_MAIN
#include "main.cpp"

#include <windows.h>

#include <cwchar>

namespace {

constexpr int ID_RESET = 1001;
constexpr int ID_SEARCH = 1002;
constexpr int ID_DEPTH = 1003;

nice::Board g_board;
std::string g_status;
std::string g_moves;
HWND g_depthEdit = nullptr;

std::wstring widen(const std::string &text) {
    return std::wstring(text.begin(), text.end());
}

std::wstring pieceText(int piece) {
    switch (piece) {
    case nice::WP: return L"\u2659";
    case nice::WN: return L"\u2658";
    case nice::WB: return L"\u2657";
    case nice::WR: return L"\u2656";
    case nice::WQ: return L"\u2655";
    case nice::WK: return L"\u2654";
    case nice::BP: return L"\u265F";
    case nice::BN: return L"\u265E";
    case nice::BB: return L"\u265D";
    case nice::BR: return L"\u265C";
    case nice::BQ: return L"\u265B";
    case nice::BK: return L"\u265A";
    default: return L"";
    }
}

void refreshMoveText() {
    auto moves = nice::legalMoves(g_board);
    std::ostringstream out;
    for (size_t i = 0; i < moves.size(); ++i) {
        if (i != 0) out << ' ';
        out << nice::moveToString(moves[i]);
    }
    g_moves = out.str();
}

void resetGame(HWND hwnd) {
    nice::loadFen(g_board, nice::START_FEN);
    g_status = "White to move. Legal moves: 20";
    refreshMoveText();
    InvalidateRect(hwnd, nullptr, TRUE);
}

int readDepth() {
    wchar_t buffer[16] = {};
    GetWindowTextW(g_depthEdit, buffer, 16);
    int depth = _wtoi(buffer);
    if (depth < 1) return 1;
    if (depth > 6) return 6;
    return depth;
}

void searchMove(HWND hwnd) {
    int depth = readDepth();
    auto moves = nice::legalMoves(g_board);
    if (moves.empty()) {
        g_status = "No legal moves.";
    } else {
        nice::Move best = nice::searchBestMove(g_board, depth);
        std::string moveText = nice::moveToString(best);
        nice::applyMove(g_board, best);
        g_status = "Engine played " + moveText + ". " + (g_board.whiteToMove ? "White" : "Black") + " to move.";
        refreshMoveText();
    }
    InvalidateRect(hwnd, nullptr, TRUE);
}

void drawTextLine(HDC hdc, const std::wstring &text, int x, int y, int width, int height) {
    RECT rect{x, y, x + width, y + height};
    DrawTextW(hdc, text.c_str(), -1, &rect, DT_LEFT | DT_TOP | DT_WORDBREAK);
}

void paint(HWND hwnd, HDC hdc) {
    RECT client{};
    GetClientRect(hwnd, &client);

    HBRUSH background = CreateSolidBrush(RGB(246, 246, 242));
    FillRect(hdc, &client, background);
    DeleteObject(background);

    int boardSize = std::min(client.right - 260, client.bottom - 40);
    boardSize = std::max(240, std::min(boardSize, 560));
    int square = boardSize / 8;
    int boardLeft = 20;
    int boardTop = 20;

    HFONT pieceFont = CreateFontW(square - 10, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, DEFAULT_CHARSET,
                                 OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
                                 DEFAULT_PITCH | FF_DONTCARE, L"Segoe UI Symbol");
    HFONT oldFont = static_cast<HFONT>(SelectObject(hdc, pieceFont));
    SetBkMode(hdc, TRANSPARENT);

    for (int rank = 7; rank >= 0; --rank) {
        for (int file = 0; file < 8; ++file) {
            int screenRank = 7 - rank;
            int left = boardLeft + file * square;
            int top = boardTop + screenRank * square;
            bool light = ((file + rank) % 2) == 0;
            HBRUSH squareBrush = CreateSolidBrush(light ? RGB(238, 214, 176) : RGB(132, 91, 62));
            RECT rect{left, top, left + square, top + square};
            FillRect(hdc, &rect, squareBrush);
            DeleteObject(squareBrush);

            std::wstring piece = pieceText(g_board.squares[rank * 8 + file]);
            if (!piece.empty()) {
                SetTextColor(hdc, nice::isWhite(g_board.squares[rank * 8 + file]) ? RGB(248, 248, 248) : RGB(24, 24, 24));
                DrawTextW(hdc, piece.c_str(), -1, &rect, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
            }
        }
    }

    SelectObject(hdc, oldFont);
    DeleteObject(pieceFont);

    HFONT uiFont = CreateFontW(18, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, DEFAULT_CHARSET,
                               OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
                               DEFAULT_PITCH | FF_DONTCARE, L"Segoe UI");
    oldFont = static_cast<HFONT>(SelectObject(hdc, uiFont));
    SetTextColor(hdc, RGB(32, 32, 32));

    int panelLeft = boardLeft + boardSize + 24;
    drawTextLine(hdc, L"Nice Chess Engine", panelLeft, 24, 220, 28);
    drawTextLine(hdc, widen(g_status), panelLeft, 64, 220, 52);
    drawTextLine(hdc, L"Legal moves", panelLeft, 132, 220, 24);
    drawTextLine(hdc, widen(g_moves), panelLeft, 160, 220, client.bottom - 180);

    SelectObject(hdc, oldFont);
    DeleteObject(uiFont);
}

LRESULT CALLBACK windowProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
    case WM_CREATE:
        CreateWindowW(L"BUTTON", L"Reset", WS_CHILD | WS_VISIBLE, 600, 24, 90, 30,
                      hwnd, reinterpret_cast<HMENU>(ID_RESET), nullptr, nullptr);
        CreateWindowW(L"BUTTON", L"Search", WS_CHILD | WS_VISIBLE, 700, 24, 90, 30,
                      hwnd, reinterpret_cast<HMENU>(ID_SEARCH), nullptr, nullptr);
        CreateWindowW(L"STATIC", L"Depth", WS_CHILD | WS_VISIBLE, 600, 66, 44, 24,
                      hwnd, nullptr, nullptr, nullptr);
        g_depthEdit = CreateWindowW(L"EDIT", L"3", WS_CHILD | WS_VISIBLE | WS_BORDER | ES_NUMBER,
                                    650, 64, 40, 26, hwnd, reinterpret_cast<HMENU>(ID_DEPTH), nullptr, nullptr);
        resetGame(hwnd);
        return 0;
    case WM_COMMAND:
        if (LOWORD(wParam) == ID_RESET) resetGame(hwnd);
        if (LOWORD(wParam) == ID_SEARCH) searchMove(hwnd);
        return 0;
    case WM_PAINT: {
        PAINTSTRUCT ps{};
        HDC hdc = BeginPaint(hwnd, &ps);
        paint(hwnd, hdc);
        EndPaint(hwnd, &ps);
        return 0;
    }
    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;
    default:
        return DefWindowProcW(hwnd, msg, wParam, lParam);
    }
}

} // namespace

int WINAPI WinMain(HINSTANCE instance, HINSTANCE, LPSTR, int showCmd) {
    const wchar_t className[] = L"NiceChessGui";

    WNDCLASSW wc{};
    wc.lpfnWndProc = windowProc;
    wc.hInstance = instance;
    wc.lpszClassName = className;
    wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
    wc.hbrBackground = reinterpret_cast<HBRUSH>(COLOR_WINDOW + 1);

    RegisterClassW(&wc);

    HWND hwnd = CreateWindowExW(0, className, L"Nice Chess Engine", WS_OVERLAPPEDWINDOW,
                                CW_USEDEFAULT, CW_USEDEFAULT, 860, 640,
                                nullptr, nullptr, instance, nullptr);
    if (!hwnd) return 1;

    ShowWindow(hwnd, showCmd);
    UpdateWindow(hwnd);

    MSG msg{};
    while (GetMessageW(&msg, nullptr, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }
    return static_cast<int>(msg.wParam);
}
