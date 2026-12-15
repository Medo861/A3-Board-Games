#define NOMINMAX
#include <windows.h>
#include <algorithm>
#include <exception>
#include <memory>
#include <string>
#include <vector>
#include "GameCatalog.h"

namespace {

const int ID_GAME = 1;
const int ID_FIRST_TYPE = 2;
const int ID_SECOND_TYPE = 3;
const int ID_START = 4;
const int ID_OPTION = 5;
const int ID_CELL_BASE = 1000;
const int TIMER_ID = 1;

HWND g_gameBox;
HWND g_firstBox;
HWND g_secondBox;
HWND g_optionLabel;
HWND g_optionBox;
HWND g_status;
HFONT g_cellFont = nullptr;
std::vector<HWND> g_cells;
std::vector<std::string> g_lastOptions;
std::unique_ptr<SessionBase> g_session;
int g_cols = 0;

HWND MakeControl(HWND parent, const char* type, const char* text, DWORD style,
    int x, int y, int w, int h, int id) {
    HWND control = CreateWindowA(type, text, WS_VISIBLE | WS_CHILD | style, x, y, w, h,
        parent, (HMENU)(INT_PTR)id, nullptr, nullptr);
    SendMessageA(control, WM_SETFONT, (WPARAM)GetStockObject(DEFAULT_GUI_FONT), TRUE);
    return control;
}

int GetSelection(HWND box) {
    return (int)SendMessageA(box, CB_GETCURSEL, 0, 0);
}

void AddItem(HWND box, const std::string& text) {
    SendMessageA(box, CB_ADDSTRING, 0, (LPARAM)text.c_str());
}

bgf::PlayerType TypeFromIndex(int index) {
    if (index == 1) return bgf::PlayerType::RANDOM;
    if (index == 2) return bgf::PlayerType::AI;
    return bgf::PlayerType::HUMAN;
}

void FillPlayerTypes() {
    bool smart = game_list()[GetSelection(g_gameBox)].has_smart_player;

    for (HWND box : { g_firstBox, g_secondBox }) {
        SendMessageA(box, CB_RESETCONTENT, 0, 0);
        AddItem(box, "Human");
        AddItem(box, "Random Computer");
        if (smart) AddItem(box, "Smart AI");
        SendMessageA(box, CB_SETCURSEL, 0, 0);
    }
}

void RefreshOptions() {
    std::vector<std::string> list = g_session->options();

    if (list != g_lastOptions) {
        SendMessageA(g_optionBox, CB_RESETCONTENT, 0, 0);
        for (const std::string& text : list) {
            AddItem(g_optionBox, text);
        }
        SendMessageA(g_optionBox, CB_SETCURSEL, 0, 0);
        g_lastOptions = list;
    }

    int visibility = list.empty() ? SW_HIDE : SW_SHOW;
    ShowWindow(g_optionLabel, visibility);
    ShowWindow(g_optionBox, visibility);
}

void UpdateScreen(HWND hwnd) {
    if (!g_session) return;

    bool over = g_session->is_over();
    int rows = g_session->rows();

    for (int r = 0; r < rows; ++r) {
        for (int c = 0; c < g_cols; ++c) {
            HWND cell = g_cells[r * g_cols + c];
            SetWindowTextA(cell, g_session->cell_text(r, c).c_str());
            EnableWindow(cell, !over);
        }
    }

    std::string status = g_session->status();
    SetWindowTextA(g_status, status.c_str());
    RefreshOptions();

    if (over) {
        MessageBoxA(hwnd, status.c_str(), "Game Over", MB_OK);
    }
}

void BuildBoard(HWND hwnd) {
    for (HWND cell : g_cells) {
        DestroyWindow(cell);
    }
    g_cells.clear();
    if (g_cellFont) DeleteObject(g_cellFont);

    int rows = g_session->rows();
    g_cols = g_session->cols();
    int size = std::min(100, 414 / std::max(rows, g_cols) - 2);
    int left = 20 + (420 - g_cols * (size + 2)) / 2;

    g_cellFont = CreateFontA(size / 2, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
        DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
        DEFAULT_QUALITY, DEFAULT_PITCH | FF_SWISS, "Segoe UI");

    for (int r = 0; r < rows; ++r) {
        for (int c = 0; c < g_cols; ++c) {
            HWND cell = CreateWindowA("BUTTON", "", WS_CHILD | WS_VISIBLE,
                left + c * (size + 2), 175 + r * (size + 2), size, size,
                hwnd, (HMENU)(INT_PTR)(ID_CELL_BASE + r * g_cols + c), nullptr, nullptr);
            SendMessageA(cell, WM_SETFONT, (WPARAM)g_cellFont, TRUE);
            if (!g_session->cell_exists(r, c)) {
                ShowWindow(cell, SW_HIDE);
            }
            g_cells.push_back(cell);
        }
    }
}

void StartGame(HWND hwnd) {
    int game = GetSelection(g_gameBox);
    bgf::PlayerType first = TypeFromIndex(GetSelection(g_firstBox));
    bgf::PlayerType second = TypeFromIndex(GetSelection(g_secondBox));

    try {
        g_session = create_session(game, first, second);
    }
    catch (const std::exception& error) {
        MessageBoxA(hwnd, error.what(), "Cannot start the game", MB_OK | MB_ICONERROR);
        return;
    }

    BuildBoard(hwnd);
    g_lastOptions.clear();
    UpdateScreen(hwnd);
}

}

LRESULT CALLBACK WindowProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    if (msg == WM_CREATE) {
        MakeControl(hwnd, "STATIC", "Game:", 0, 20, 17, 60, 20, 0);
        g_gameBox = MakeControl(hwnd, "COMBOBOX", "", CBS_DROPDOWNLIST | WS_VSCROLL,
            80, 13, 360, 250, ID_GAME);

        MakeControl(hwnd, "STATIC", "Player 1:", 0, 20, 52, 60, 20, 0);
        g_firstBox = MakeControl(hwnd, "COMBOBOX", "", CBS_DROPDOWNLIST | WS_VSCROLL,
            80, 48, 140, 150, ID_FIRST_TYPE);

        MakeControl(hwnd, "STATIC", "Player 2:", 0, 235, 52, 60, 20, 0);
        g_secondBox = MakeControl(hwnd, "COMBOBOX", "", CBS_DROPDOWNLIST | WS_VSCROLL,
            295, 48, 145, 150, ID_SECOND_TYPE);

        MakeControl(hwnd, "BUTTON", "Start / New Game", BS_PUSHBUTTON, 20, 82, 420, 28, ID_START);
        g_status = MakeControl(hwnd, "STATIC", "", SS_CENTER, 20, 118, 420, 20, 0);

        g_optionLabel = MakeControl(hwnd, "STATIC", "Choose:", 0, 20, 146, 60, 20, 0);
        g_optionBox = MakeControl(hwnd, "COMBOBOX", "", CBS_DROPDOWNLIST | WS_VSCROLL,
            80, 142, 120, 250, ID_OPTION);

        for (const GameInfo& game : game_list()) {
            AddItem(g_gameBox, game.title);
        }
        SendMessageA(g_gameBox, CB_SETCURSEL, 0, 0);

        FillPlayerTypes();
        StartGame(hwnd);
        SetTimer(hwnd, TIMER_ID, 400, nullptr);
        return 0;
    }

    if (msg == WM_COMMAND) {
        int id = LOWORD(wParam);
        int code = HIWORD(wParam);

        if (id == ID_GAME && code == CBN_SELCHANGE) {
            FillPlayerTypes();
        }
        else if (id == ID_START) {
            StartGame(hwnd);
        }
        else if (id >= ID_CELL_BASE && g_session) {
            int index = id - ID_CELL_BASE;
            int option = GetSelection(g_optionBox);
            g_session->click(index / g_cols, index % g_cols, option);
            UpdateScreen(hwnd);
        }
        return 0;
    }

    if (msg == WM_TIMER) {
        if (g_session && g_session->computer_to_move()) {
            g_session->computer_turn();
            UpdateScreen(hwnd);
        }
        return 0;
    }

    if (msg == WM_DESTROY) {
        KillTimer(hwnd, TIMER_ID);
        if (g_cellFont) DeleteObject(g_cellFont);
        PostQuitMessage(0);
        return 0;
    }

    return DefWindowProcA(hwnd, msg, wParam, lParam);
}

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE, LPSTR, int nCmdShow) {
    WNDCLASSA wc = {};
    wc.lpfnWndProc = WindowProc;
    wc.hInstance = hInstance;
    wc.lpszClassName = "BoardGamesWindow";
    wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
    wc.hCursor = LoadCursorA(nullptr, MAKEINTRESOURCEA(32512));
    RegisterClassA(&wc);

    DWORD style = WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX;
    RECT area = { 0, 0, 460, 620 };
    AdjustWindowRect(&area, style, FALSE);

    HWND hwnd = CreateWindowA("BoardGamesWindow", "Board Games", style,
        CW_USEDEFAULT, CW_USEDEFAULT, area.right - area.left, area.bottom - area.top,
        nullptr, nullptr, hInstance, nullptr);

    ShowWindow(hwnd, nCmdShow);

    MSG msg;
    while (GetMessageA(&msg, nullptr, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessageA(&msg);
    }
    return 0;
}
