#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

#include "Numerical_XO.h"
#include <memory>
#include <string>

namespace {

enum class GameMode {
    PvP,
    PvRandom
};

constexpr int BTN_CELL_BASE = 100;
constexpr int BTN_NUM_BASE  = 150; // 151..159 for numbers 1..9
constexpr int BTN_PVP       = 201;
constexpr int BTN_PVRANDOM  = 202;
constexpr int BTN_RESET     = 203;

struct AppState {
    HWND hwnd = nullptr;
    HWND statusLabel = nullptr;
    HWND modePvP = nullptr;
    HWND modePvRandom = nullptr;
    HWND resetBtn = nullptr;
    HWND cellButtons[3][3] = {};
    HWND numButtons[10] = {}; // index 1..9
    HFONT uiFont = nullptr;
    HFONT boardFont = nullptr;
    HFONT numFont = nullptr;

    GameMode mode = GameMode::PvP;
    std::unique_ptr<NumericalTicTacToeBoard> board;
    std::shared_ptr<bgf::Player<int>> player1; // odd: 1,3,5,7,9
    std::shared_ptr<bgf::Player<int>> player2; // even: 2,4,6,8
    int turnIndex = 0; // 0 -> odd player, 1 -> even player
    bool usedNumbers[10] = {};
    bool gameOver = false;

    bool hasTarget = false;
    int targetR = -1;
    int targetC = -1;
};

int cell_id(int r, int c) {
    return BTN_CELL_BASE + r * 3 + c;
}

int num_id(int n) {
    return BTN_NUM_BASE + n;
}

bool is_random_player(const std::shared_ptr<bgf::Player<int>>& player) {
    if (!player) return false;
    return dynamic_cast<bgf::RandomPlayer<int>*>(player.get()) != nullptr;
}

bool is_odd_turn(const AppState* app) {
    return (app->turnIndex % 2) == 0;
}

void set_status(AppState* app, const std::string& text) {
    if (app && app->statusLabel) {
        SetWindowTextA(app->statusLabel, text.c_str());
    }
}

void clear_target(AppState* app) {
    if (!app) return;
    app->hasTarget = false;
    app->targetR = -1;
    app->targetC = -1;
}

std::string make_turn_prompt(const AppState* app) {
    std::shared_ptr<bgf::Player<int>> active = (app->turnIndex == 0) ? app->player1 : app->player2;
    std::string parity = is_odd_turn(app) ? "ODD (1,3,5,7,9)" : "EVEN (2,4,6,8)";
    if (app->hasTarget) {
        return active->get_name() + " -> Cell (" + std::to_string(app->targetR) + "," +
               std::to_string(app->targetC) + "): pick an " + parity + " number";
    }
    return active->get_name() + "'s turn - click an empty cell, then pick an " + parity;
}

void sync_board_ui(AppState* app) {
    if (!app || !app->board) return;
    auto matrix = app->board->get_board_matrix();

    std::shared_ptr<bgf::Player<int>> active = (app->turnIndex == 0) ? app->player1 : app->player2;
    bool humanTurn = !app->gameOver && !is_random_player(active);
    bool wantOdd = is_odd_turn(app);

    for (int r = 0; r < 3; ++r) {
        for (int c = 0; c < 3; ++c) {
            HWND btn = app->cellButtons[r][c];
            if (!btn) continue;

            int val = matrix[r][c];
            std::string label;
            if (val != 0) {
                label = std::to_string(val);
            } else if (humanTurn && app->hasTarget && app->targetR == r && app->targetC == c) {
                label = "?";
            }

            SetWindowTextA(btn, label.c_str());
            EnableWindow(btn, (humanTurn && val == 0) ? TRUE : FALSE);
        }
    }

    for (int n = 1; n <= 9; ++n) {
        HWND nBtn = app->numButtons[n];
        if (!nBtn) continue;

        bool parityOk = wantOdd ? ((n % 2) == 1) : ((n % 2) == 0);
        bool canPick = humanTurn && app->hasTarget && !app->usedNumbers[n] && parityOk;
        EnableWindow(nBtn, canPick ? TRUE : FALSE);
    }
}

bool check_game_end(AppState* app, const std::shared_ptr<bgf::Player<int>>& lastPlayer) {
    if (app->board->is_win(*lastPlayer)) {
        app->gameOver = true;
        clear_target(app);
        set_status(app, lastPlayer->get_name() + " wins (sum = 15)! Click Reset to play again.");
        sync_board_ui(app);
        return true;
    }
    if (app->board->is_draw(*lastPlayer)) {
        app->gameOver = true;
        clear_target(app);
        set_status(app, "Draw game! All 9 cells filled. Click Reset to play again.");
        sync_board_ui(app);
        return true;
    }
    return false;
}

void run_random_turn_if_needed(AppState* app) {
    if (!app || app->gameOver || !app->board) return;

    while (!app->gameOver) {
        std::shared_ptr<bgf::Player<int>> active = (app->turnIndex == 0) ? app->player1 : app->player2;
        if (!is_random_player(active)) {
            break;
        }

        std::optional<bgf::Move<int>> autoMove = active->choose_move();
        if (!autoMove.has_value()) {
            break;
        }

        int num = autoMove->get_symbol();
        if (!app->board->update_board(*autoMove)) {
            break;
        }

        if (num >= 1 && num <= 9) {
            app->usedNumbers[num] = true;
        }

        if (check_game_end(app, active)) {
            return;
        }

        app->turnIndex = 1 - app->turnIndex;
        clear_target(app);
        sync_board_ui(app);
        set_status(app, make_turn_prompt(app));
    }
}

void start_new_game(AppState* app) {
    if (!app) return;

    app->board = std::make_unique<NumericalTicTacToeBoard>();
    app->turnIndex = 0;
    app->gameOver = false;
    clear_target(app);
    for (int i = 0; i < 10; ++i) {
        app->usedNumbers[i] = false;
    }

    app->player1 = std::make_shared<bgf::Player<int>>("Player 1 (Odd)", 1, bgf::PlayerType::HUMAN);
    if (app->mode == GameMode::PvRandom) {
        app->player2 = std::make_shared<bgf::RandomPlayer<int>>("Random (Even)", 2);
    } else {
        app->player2 = std::make_shared<bgf::Player<int>>("Player 2 (Even)", 2, bgf::PlayerType::HUMAN);
    }

    app->player1->set_board_ptr(app->board.get());
    app->player2->set_board_ptr(app->board.get());

    sync_board_ui(app);
    set_status(app, make_turn_prompt(app));
    run_random_turn_if_needed(app);
}

void handle_cell_click(AppState* app, int r, int c) {
    if (!app || app->gameOver || !app->board) return;

    std::shared_ptr<bgf::Player<int>> active = (app->turnIndex == 0) ? app->player1 : app->player2;
    if (is_random_player(active)) return;

    if (app->board->get_cell(r, c) != 0) return;

    if (app->hasTarget && app->targetR == r && app->targetC == c) {
        clear_target(app);
    } else {
        app->hasTarget = true;
        app->targetR = r;
        app->targetC = c;
    }

    sync_board_ui(app);
    set_status(app, make_turn_prompt(app));
}

void handle_number_click(AppState* app, int number) {
    if (!app || app->gameOver || !app->board || !app->hasTarget) return;

    std::shared_ptr<bgf::Player<int>> active = (app->turnIndex == 0) ? app->player1 : app->player2;
    if (is_random_player(active)) return;

    bgf::Move<int> move(app->targetR, app->targetC, number);
    if (!app->board->update_board(move)) {
        return;
    }

    app->usedNumbers[number] = true;
    clear_target(app);

    if (check_game_end(app, active)) {
        return;
    }

    app->turnIndex = 1 - app->turnIndex;
    sync_board_ui(app);
    set_status(app, make_turn_prompt(app));

    run_random_turn_if_needed(app);
}

LRESULT CALLBACK NumericalWndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    AppState* app = reinterpret_cast<AppState*>(GetWindowLongPtrA(hwnd, GWLP_USERDATA));

    switch (msg) {
    case WM_CREATE: {
        auto* cs = reinterpret_cast<CREATESTRUCTA*>(lParam);
        app = static_cast<AppState*>(cs->lpCreateParams);
        app->hwnd = hwnd;
        SetWindowLongPtrA(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(app));

        app->uiFont = CreateFontA(
            -15, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
            DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
            CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_SWISS, "Segoe UI");

        app->boardFont = CreateFontA(
            -26, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
            DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
            CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_SWISS, "Segoe UI");

        app->numFont = CreateFontA(
            -18, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
            DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
            CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_SWISS, "Segoe UI");

        app->modePvP = CreateWindowA("BUTTON", "Human vs Human",
            WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
            16, 15, 140, 32, hwnd, reinterpret_cast<HMENU>(BTN_PVP), cs->hInstance, nullptr);

        app->modePvRandom = CreateWindowA("BUTTON", "Human vs Random (Even)",
            WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
            164, 15, 185, 32, hwnd, reinterpret_cast<HMENU>(BTN_PVRANDOM), cs->hInstance, nullptr);

        app->resetBtn = CreateWindowA("BUTTON", "Reset",
            WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
            502, 15, 68, 32, hwnd, reinterpret_cast<HMENU>(BTN_RESET), cs->hInstance, nullptr);

        app->statusLabel = CreateWindowA("STATIC", "",
            WS_CHILD | WS_VISIBLE | SS_CENTERIMAGE,
            16, 56, 554, 28, hwnd, nullptr, cs->hInstance, nullptr);

        const int btnW = 86;
        const int btnH = 74;
        const int gapX = 12;
        const int gapY = 12;
        const int startX = 150;
        const int startY = 92;

        for (int r = 0; r < 3; ++r) {
            for (int c = 0; c < 3; ++c) {
                int x = startX + c * (btnW + gapX);
                int y = startY + r * (btnH + gapY);
                HWND btn = CreateWindowA(
                    "BUTTON", "",
                    WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                    x, y, btnW, btnH,
                    hwnd, reinterpret_cast<HMENU>(static_cast<INT_PTR>(cell_id(r, c))),
                    cs->hInstance, nullptr);
                SendMessageA(btn, WM_SETFONT, reinterpret_cast<WPARAM>(app->boardFont), TRUE);
                app->cellButtons[r][c] = btn;
            }
        }

        const int numW = 48;
        const int numH = 42;
        const int numGap = 8;
        const int numStartX = 48;
        const int numY = 352;

        for (int n = 1; n <= 9; ++n) {
            int x = numStartX + (n - 1) * (numW + numGap);
            std::string label = std::to_string(n);
            HWND nBtn = CreateWindowA(
                "BUTTON", label.c_str(),
                WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                x, numY, numW, numH,
                hwnd, reinterpret_cast<HMENU>(static_cast<INT_PTR>(num_id(n))),
                cs->hInstance, nullptr);
            SendMessageA(nBtn, WM_SETFONT, reinterpret_cast<WPARAM>(app->numFont), TRUE);
            app->numButtons[n] = nBtn;
        }

        HWND controls[] = {
            app->modePvP, app->modePvRandom, app->resetBtn, app->statusLabel
        };
        for (HWND ctl : controls) {
            SendMessageA(ctl, WM_SETFONT, reinterpret_cast<WPARAM>(app->uiFont), TRUE);
        }

        start_new_game(app);
        return 0;
    }

    case WM_COMMAND: {
        if (!app) break;
        int id = LOWORD(wParam);

        if (id == BTN_PVP) {
            app->mode = GameMode::PvP;
            start_new_game(app);
            return 0;
        }
        if (id == BTN_PVRANDOM) {
            app->mode = GameMode::PvRandom;
            start_new_game(app);
            return 0;
        }
        if (id == BTN_RESET) {
            start_new_game(app);
            return 0;
        }
        if (id >= BTN_CELL_BASE && id < BTN_CELL_BASE + 9) {
            int offset = id - BTN_CELL_BASE;
            int r = offset / 3;
            int c = offset % 3;
            handle_cell_click(app, r, c);
            return 0;
        }
        if (id > BTN_NUM_BASE && id <= BTN_NUM_BASE + 9) {
            int n = id - BTN_NUM_BASE;
            handle_number_click(app, n);
            return 0;
        }
        break;
    }

    case WM_DESTROY: {
        if (app) {
            if (app->uiFont) DeleteObject(app->uiFont);
            if (app->boardFont) DeleteObject(app->boardFont);
            if (app->numFont) DeleteObject(app->numFont);
        }
        PostQuitMessage(0);
        return 0;
    }
    }

    return DefWindowProcA(hwnd, msg, wParam, lParam);
}

} // namespace

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE, LPSTR, int nCmdShow) {
    const char* kClassName = "NumericalXOWin32Class";

    WNDCLASSEXA wc = {};
    wc.cbSize = sizeof(wc);
    wc.lpfnWndProc = NumericalWndProc;
    wc.hInstance = hInstance;
    wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
    wc.hbrBackground = reinterpret_cast<HBRUSH>(COLOR_WINDOW);
    wc.lpszClassName = kClassName;

    if (!RegisterClassExA(&wc)) {
        return 1;
    }

    AppState app;
    HWND hwnd = CreateWindowExA(
        0,
        kClassName,
        "Numerical X-O (Win32)",
        WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX,
        CW_USEDEFAULT, CW_USEDEFAULT, 595, 450,
        nullptr, nullptr, hInstance, &app);

    if (!hwnd) {
        return 1;
    }

    ShowWindow(hwnd, nCmdShow);
    UpdateWindow(hwnd);

    MSG msg = {};
    while (GetMessageA(&msg, nullptr, 0, 0) > 0) {
        TranslateMessage(&msg);
        DispatchMessageA(&msg);
    }

    return static_cast<int>(msg.wParam);
}