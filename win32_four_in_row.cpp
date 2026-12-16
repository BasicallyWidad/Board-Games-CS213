#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

#include "Four_in_a_row.h"
#include <memory>
#include <string>

namespace {

enum class GameMode {
    PvP,
    PvAI,
    AIvP,
    PvRandom
};

constexpr int BTN_CELL_BASE = 100;
constexpr int BTN_PVP       = 201;
constexpr int BTN_PVAI      = 202;
constexpr int BTN_AIVP      = 203;
constexpr int BTN_PVRANDOM  = 204;
constexpr int BTN_RESET     = 205;

struct AppState {
    HWND hwnd = nullptr;
    HWND statusLabel = nullptr;
    HWND modePvP = nullptr;
    HWND modePvAI = nullptr;
    HWND modeAIvP = nullptr;
    HWND modePvRandom = nullptr;
    HWND resetBtn = nullptr;
    HWND cellButtons[FourInRow_Board::ROWS][FourInRow_Board::COLS] = {};
    HFONT uiFont = nullptr;
    HFONT boardFont = nullptr;

    GameMode mode = GameMode::PvAI;
    std::unique_ptr<FourInRow_Board> board;
    std::shared_ptr<bgf::Player<char>> playerX;
    std::shared_ptr<bgf::Player<char>> playerO;
    char currentTurn = 'X';
    bool gameOver = false;
};

int cell_id(int r, int c) {
    return BTN_CELL_BASE + r * FourInRow_Board::COLS + c;
}

bool is_auto_player(const std::shared_ptr<bgf::Player<char>>& player) {
    if (!player) return false;
    return dynamic_cast<FourInRow_AIPlayer*>(player.get()) != nullptr ||
           dynamic_cast<bgf::RandomPlayer<char>*>(player.get()) != nullptr;
}

void set_status(AppState* app, const std::string& text) {
    if (app && app->statusLabel) {
        SetWindowTextA(app->statusLabel, text.c_str());
    }
}

void sync_board_ui(AppState* app) {
    if (!app || !app->board) return;
    auto matrix = app->board->get_board_matrix();

    std::shared_ptr<bgf::Player<char>> active =
        (app->currentTurn == 'X') ? app->playerX : app->playerO;
    bool humanTurn = !app->gameOver && !is_auto_player(active);

    for (int r = 0; r < FourInRow_Board::ROWS; ++r) {
        for (int c = 0; c < FourInRow_Board::COLS; ++c) {
            HWND btn = app->cellButtons[r][c];
            if (!btn) continue;

            char ch = matrix[r][c];
            if (ch == 'X') {
                SetWindowTextA(btn, "X");
            } else if (ch == 'O') {
                SetWindowTextA(btn, "O");
            } else {
                SetWindowTextA(btn, "");
            }

            int dropRow = app->board->lowest_empty_row(c);
            bool canClick = humanTurn && (dropRow != -1) && (ch == FourInRow_Board::BLANK);
            EnableWindow(btn, canClick ? TRUE : FALSE);
        }
    }
}

bool check_game_end(AppState* app) {
    bgf::Player<char> probeX("X", 'X', bgf::PlayerType::HUMAN);
    bgf::Player<char> probeO("O", 'O', bgf::PlayerType::HUMAN);

    if (app->board->is_win(probeX)) {
        app->gameOver = true;
        set_status(app, "Player X wins! Click Reset to play again.");
        sync_board_ui(app);
        return true;
    }
    if (app->board->is_win(probeO)) {
        app->gameOver = true;
        set_status(app, "Player O wins! Click Reset to play again.");
        sync_board_ui(app);
        return true;
    }
    if (app->board->is_draw(probeX)) {
        app->gameOver = true;
        set_status(app, "Draw game! Click Reset to play again.");
        sync_board_ui(app);
        return true;
    }
    return false;
}

void run_ai_turn_if_needed(AppState* app) {
    if (!app || app->gameOver || !app->board) return;

    while (!app->gameOver) {
        std::shared_ptr<bgf::Player<char>> active =
            (app->currentTurn == 'X') ? app->playerX : app->playerO;

        if (!is_auto_player(active)) {
            break;
        }

        std::optional<bgf::Move<char>> autoMove = active->choose_move();
        if (!autoMove.has_value()) {
            break;
        }

        if (!app->board->update_board(*autoMove)) {
            break;
        }

        if (check_game_end(app)) {
            return;
        }

        app->currentTurn = (app->currentTurn == 'X') ? 'O' : 'X';
        sync_board_ui(app);
        set_status(app, (app->currentTurn == 'X')
            ? "Turn: Player X (choose a column)"
            : "Turn: Player O (choose a column)");
    }
}

void start_new_game(AppState* app) {
    if (!app) return;

    app->board = std::make_unique<FourInRow_Board>();
    app->currentTurn = 'X';
    app->gameOver = false;

    switch (app->mode) {
    case GameMode::PvP:
        app->playerX = std::make_shared<bgf::Player<char>>("Player X", 'X', bgf::PlayerType::HUMAN);
        app->playerO = std::make_shared<bgf::Player<char>>("Player O", 'O', bgf::PlayerType::HUMAN);
        break;
    case GameMode::PvAI:
        app->playerX = std::make_shared<bgf::Player<char>>("Player X", 'X', bgf::PlayerType::HUMAN);
        app->playerO = std::make_shared<FourInRow_AIPlayer>("Connect-4 AI", 'O');
        break;
    case GameMode::AIvP:
        app->playerX = std::make_shared<FourInRow_AIPlayer>("Connect-4 AI", 'X');
        app->playerO = std::make_shared<bgf::Player<char>>("Player O", 'O', bgf::PlayerType::HUMAN);
        break;
    case GameMode::PvRandom:
        app->playerX = std::make_shared<bgf::Player<char>>("Player X", 'X', bgf::PlayerType::HUMAN);
        app->playerO = std::make_shared<bgf::RandomPlayer<char>>("Random Computer", 'O');
        break;
    }

    app->playerX->set_board_ptr(app->board.get());
    app->playerO->set_board_ptr(app->board.get());

    sync_board_ui(app);
    set_status(app, "Turn: Player X (choose a column)");
    run_ai_turn_if_needed(app);
}

void handle_cell_click(AppState* app, int r, int c) {
    (void)r;
    if (!app || app->gameOver || !app->board) return;

    int targetRow = app->board->lowest_empty_row(c);
    if (targetRow == -1) return;

    bgf::Move<char> move(targetRow, c, app->currentTurn);
    if (!app->board->update_board(move)) {
        return;
    }

    if (check_game_end(app)) {
        return;
    }

    app->currentTurn = (app->currentTurn == 'X') ? 'O' : 'X';
    sync_board_ui(app);
    set_status(app, (app->currentTurn == 'X')
        ? "Turn: Player X (choose a column)"
        : "Turn: Player O (choose a column)");

    run_ai_turn_if_needed(app);
}

LRESULT CALLBACK FourInRowWndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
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
            -22, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
            DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
            CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_SWISS, "Segoe UI");

        app->modePvP = CreateWindowA("BUTTON", "Human vs Human",
            WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
            16, 15, 118, 32, hwnd, reinterpret_cast<HMENU>(BTN_PVP), cs->hInstance, nullptr);

        app->modePvAI = CreateWindowA("BUTTON", "Human vs AI (O)",
            WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
            140, 15, 118, 32, hwnd, reinterpret_cast<HMENU>(BTN_PVAI), cs->hInstance, nullptr);

        app->modeAIvP = CreateWindowA("BUTTON", "AI (X) vs Human",
            WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
            264, 15, 118, 32, hwnd, reinterpret_cast<HMENU>(BTN_AIVP), cs->hInstance, nullptr);

        app->modePvRandom = CreateWindowA("BUTTON", "vs Random (O)",
            WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
            388, 15, 108, 32, hwnd, reinterpret_cast<HMENU>(BTN_PVRANDOM), cs->hInstance, nullptr);

        app->resetBtn = CreateWindowA("BUTTON", "Reset",
            WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
            502, 15, 68, 32, hwnd, reinterpret_cast<HMENU>(BTN_RESET), cs->hInstance, nullptr);

        app->statusLabel = CreateWindowA("STATIC", "Turn: Player X",
            WS_CHILD | WS_VISIBLE | SS_CENTERIMAGE,
            16, 56, 554, 28, hwnd, nullptr, cs->hInstance, nullptr);

        const int btnW = 64;
        const int btnH = 56;
        const int gapX = 8;
        const int gapY = 8;
        const int startX = 45;
        const int startY = 94;

        for (int r = 0; r < FourInRow_Board::ROWS; ++r) {
            for (int c = 0; c < FourInRow_Board::COLS; ++c) {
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

        HWND controls[] = {
            app->modePvP, app->modePvAI, app->modeAIvP,
            app->modePvRandom, app->resetBtn, app->statusLabel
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
        if (id == BTN_PVAI) {
            app->mode = GameMode::PvAI;
            start_new_game(app);
            return 0;
        }
        if (id == BTN_AIVP) {
            app->mode = GameMode::AIvP;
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
        if (id >= BTN_CELL_BASE && id < BTN_CELL_BASE + FourInRow_Board::ROWS * FourInRow_Board::COLS) {
            int offset = id - BTN_CELL_BASE;
            int r = offset / FourInRow_Board::COLS;
            int c = offset % FourInRow_Board::COLS;
            handle_cell_click(app, r, c);
            return 0;
        }
        break;
    }

    case WM_DESTROY: {
        if (app) {
            if (app->uiFont) DeleteObject(app->uiFont);
            if (app->boardFont) DeleteObject(app->boardFont);
        }
        PostQuitMessage(0);
        return 0;
    }
    }

    return DefWindowProcA(hwnd, msg, wParam, lParam);
}

} // namespace

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE, LPSTR, int nCmdShow) {
    const char* kClassName = "FourInRowAIWin32Class";

    WNDCLASSEXA wc = {};
    wc.cbSize = sizeof(wc);
    wc.lpfnWndProc = FourInRowWndProc;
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
        "Four-in-a-Row (Win32)",
        WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX,
        CW_USEDEFAULT, CW_USEDEFAULT, 595, 515,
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