#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

#include "4x4_XO.h"
#include <cmath>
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
    HWND cellButtons[4][4] = {};
    HFONT uiFont = nullptr;
    HFONT boardFont = nullptr;

    GameMode mode = GameMode::PvAI;
    std::unique_ptr<XO4x4Board> board;
    std::shared_ptr<bgf::Player<char>> playerX;
    std::shared_ptr<bgf::Player<char>> playerO;
    char currentTurn = 'X';
    bool gameOver = false;

    bool hasSelection = false;
    int selectedR = -1;
    int selectedC = -1;
};

int cell_id(int r, int c) {
    return BTN_CELL_BASE + r * 4 + c;
}

bool is_auto_player(const std::shared_ptr<bgf::Player<char>>& player) {
    if (!player) return false;
    return dynamic_cast<XO4x4MinimaxPlayer*>(player.get()) != nullptr ||
           dynamic_cast<bgf::RandomPlayer<char>*>(player.get()) != nullptr;
}

bool is_adjacent_step(int r1, int c1, int r2, int c2) {
    return std::abs(r1 - r2) + std::abs(c1 - c2) == 1;
}

void set_status(AppState* app, const std::string& text) {
    if (app && app->statusLabel) {
        SetWindowTextA(app->statusLabel, text.c_str());
    }
}

void clear_selection(AppState* app) {
    if (!app) return;
    app->hasSelection = false;
    app->selectedR = -1;
    app->selectedC = -1;
}

void sync_board_ui(AppState* app) {
    if (!app || !app->board) return;
    auto matrix = app->board->get_board_matrix();

    std::shared_ptr<bgf::Player<char>> active =
        (app->currentTurn == 'X') ? app->playerX : app->playerO;
    bool humanTurn = !app->gameOver && !is_auto_player(active);

    for (int r = 0; r < 4; ++r) {
        for (int c = 0; c < 4; ++c) {
            HWND btn = app->cellButtons[r][c];
            if (!btn) continue;

            char ch = matrix[r][c];
            std::string label;
            if (ch == 'X' || ch == 'O') {
                label = std::string(1, ch);
                if (app->hasSelection && app->selectedR == r && app->selectedC == c) {
                    label = "[" + label + "]";
                }
            } else if (humanTurn && app->hasSelection &&
                       is_adjacent_step(app->selectedR, app->selectedC, r, c)) {
                label = ".";
            }

            SetWindowTextA(btn, label.c_str());

            bool canClick = false;
            if (humanTurn) {
                if (!app->hasSelection) {
                    // Allow clicking your own piece to select it, or an empty adjacent cell
                    if (ch == app->currentTurn) {
                        canClick = true;
                    } else if (ch == ' ') {
                        if ((r > 0 && matrix[r - 1][c] == app->currentTurn) ||
                            (r + 1 < 4 && matrix[r + 1][c] == app->currentTurn) ||
                            (c > 0 && matrix[r][c - 1] == app->currentTurn) ||
                            (c + 1 < 4 && matrix[r][c + 1] == app->currentTurn)) {
                            canClick = true;
                        }
                    }
                } else {
                    // Allow switching to another own piece, deselecting, or moving to adjacent blank
                    if (ch == app->currentTurn ||
                        (ch == ' ' && is_adjacent_step(app->selectedR, app->selectedC, r, c))) {
                        canClick = true;
                    }
                }
            }

            EnableWindow(btn, canClick ? TRUE : FALSE);
        }
    }
}

bool check_game_end(AppState* app) {
    bgf::Player<char> probeX("X", 'X', bgf::PlayerType::HUMAN);
    bgf::Player<char> probeO("O", 'O', bgf::PlayerType::HUMAN);

    if (app->board->is_win(probeX)) {
        app->gameOver = true;
        clear_selection(app);
        set_status(app, "Player X wins! Click Reset to play again.");
        sync_board_ui(app);
        return true;
    }
    if (app->board->is_win(probeO)) {
        app->gameOver = true;
        clear_selection(app);
        set_status(app, "Player O wins! Click Reset to play again.");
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
            app->gameOver = true;
            set_status(app, "No valid moves left! Click Reset to play again.");
            sync_board_ui(app);
            return;
        }

        if (!app->board->update_board(*autoMove)) {
            break;
        }

        if (check_game_end(app)) {
            return;
        }

        app->currentTurn = (app->currentTurn == 'X') ? 'O' : 'X';
        clear_selection(app);
        sync_board_ui(app);
        set_status(app, (app->currentTurn == 'X')
            ? "Turn: Player X (select a piece)"
            : "Turn: Player O (select a piece)");
    }
}

void start_new_game(AppState* app) {
    if (!app) return;

    app->board = std::make_unique<XO4x4Board>();
    app->currentTurn = 'X';
    app->gameOver = false;
    clear_selection(app);

    switch (app->mode) {
    case GameMode::PvP:
        app->playerX = std::make_shared<bgf::Player<char>>("Player X", 'X', bgf::PlayerType::HUMAN);
        app->playerO = std::make_shared<bgf::Player<char>>("Player O", 'O', bgf::PlayerType::HUMAN);
        break;
    case GameMode::PvAI:
        app->playerX = std::make_shared<bgf::Player<char>>("Player X", 'X', bgf::PlayerType::HUMAN);
        app->playerO = std::make_shared<XO4x4MinimaxPlayer>("Minimax AI", 'O');
        break;
    case GameMode::AIvP:
        app->playerX = std::make_shared<XO4x4MinimaxPlayer>("Minimax AI", 'X');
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
    set_status(app, "Turn: Player X (select a piece)");
    run_ai_turn_if_needed(app);
}

void commit_human_move(AppState* app, int fromR, int fromC, int toR, int toC) {
    bgf::Move<char> move(toR, toC, app->currentTurn, std::make_pair(fromR, fromC));
    if (!app->board->update_board(move)) {
        return;
    }

    clear_selection(app);
    if (check_game_end(app)) {
        return;
    }

    app->currentTurn = (app->currentTurn == 'X') ? 'O' : 'X';
    sync_board_ui(app);
    set_status(app, (app->currentTurn == 'X')
        ? "Turn: Player X (select a piece)"
        : "Turn: Player O (select a piece)");

    run_ai_turn_if_needed(app);
}

void handle_cell_click(AppState* app, int r, int c) {
    if (!app || app->gameOver || !app->board) return;

    std::shared_ptr<bgf::Player<char>> active =
        (app->currentTurn == 'X') ? app->playerX : app->playerO;
    if (is_auto_player(active)) return;

    auto matrix = app->board->get_board_matrix();
    char ch = matrix[r][c];

    if (!app->hasSelection) {
        if (ch == app->currentTurn) {
            app->hasSelection = true;
            app->selectedR = r;
            app->selectedC = c;
            sync_board_ui(app);
            set_status(app, "Selected (" + std::to_string(r) + ", " + std::to_string(c) +
                           ") - click an adjacent empty spot (.)");
            return;
        }

        if (ch == ' ') {
            // If exactly one adjacent piece belongs to currentTurn, move it directly
            int matchR = -1, matchC = -1, matches = 0;
            const int dr[4] = {-1, 1, 0, 0};
            const int dc[4] = {0, 0, -1, 1};
            for (int d = 0; d < 4; ++d) {
                int nr = r + dr[d];
                int nc = c + dc[d];
                if (nr >= 0 && nr < 4 && nc >= 0 && nc < 4 && matrix[nr][nc] == app->currentTurn) {
                    matchR = nr;
                    matchC = nc;
                    ++matches;
                }
            }
            if (matches == 1) {
                commit_human_move(app, matchR, matchC, r, c);
            }
        }
        return;
    }

    // Clicking the already-selected piece toggles selection off
    if (app->selectedR == r && app->selectedC == c) {
        clear_selection(app);
        sync_board_ui(app);
        set_status(app, (app->currentTurn == 'X')
            ? "Turn: Player X (select a piece)"
            : "Turn: Player O (select a piece)");
        return;
    }

    // Clicking another piece of currentTurn switches selection
    if (ch == app->currentTurn) {
        app->selectedR = r;
        app->selectedC = c;
        sync_board_ui(app);
        set_status(app, "Selected (" + std::to_string(r) + ", " + std::to_string(c) +
                       ") - click an adjacent empty spot (.)");
        return;
    }

    // Clicking an adjacent empty cell commits the move
    if (ch == ' ' && is_adjacent_step(app->selectedR, app->selectedC, r, c)) {
        commit_human_move(app, app->selectedR, app->selectedC, r, c);
    }
}

LRESULT CALLBACK XO4x4WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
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
            -24, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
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

        const int btnW = 84;
        const int btnH = 74;
        const int gapX = 12;
        const int gapY = 12;
        const int startX = 104;
        const int startY = 96;

        for (int r = 0; r < 4; ++r) {
            for (int c = 0; c < 4; ++c) {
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
        if (id >= BTN_CELL_BASE && id < BTN_CELL_BASE + 16) {
            int offset = id - BTN_CELL_BASE;
            int r = offset / 4;
            int c = offset % 4;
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
    const char* kClassName = "XO4x4MinimaxWin32Class";

    WNDCLASSEXA wc = {};
    wc.cbSize = sizeof(wc);
    wc.lpfnWndProc = XO4x4WndProc;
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
        "4x4 X-O (Win32)",
        WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX,
        CW_USEDEFAULT, CW_USEDEFAULT, 595, 455,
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