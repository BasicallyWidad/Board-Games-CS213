#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

#include "WordTicTacToe.h"
#include <cctype>
#include <fstream>
#include <memory>
#include <string>

namespace {

enum class GameMode {
    PvP,
    PvAI,
    AIvP,
    PvRandom
};

constexpr int BTN_CELL_BASE   = 100;
constexpr int BTN_LETTER_BASE = 150; // 150..175 for 'A'..'Z'
constexpr int BTN_PVP         = 201;
constexpr int BTN_PVAI        = 202;
constexpr int BTN_AIVP        = 203;
constexpr int BTN_PVRANDOM    = 204;
constexpr int BTN_RESET       = 205;

struct AppState {
    HWND hwnd = nullptr;
    HWND statusLabel = nullptr;
    HWND modePvP = nullptr;
    HWND modePvAI = nullptr;
    HWND modeAIvP = nullptr;
    HWND modePvRandom = nullptr;
    HWND resetBtn = nullptr;
    HWND cellButtons[3][3] = {};
    HWND letterButtons[26] = {};
    HFONT uiFont = nullptr;
    HFONT boardFont = nullptr;
    HFONT letterFont = nullptr;

    GameMode mode = GameMode::PvAI;
    std::string dictPath = "dic.txt";
    std::unique_ptr<WordBoard> board;
    std::shared_ptr<bgf::Player<char>> player1;
    std::shared_ptr<bgf::Player<char>> player2;
    int turnIndex = 0; // 0 -> player1, 1 -> player2
    bool gameOver = false;

    bool hasTarget = false;
    int targetR = -1;
    int targetC = -1;
};

int cell_id(int r, int c) {
    return BTN_CELL_BASE + r * 3 + c;
}

int letter_id(int idx) {
    return BTN_LETTER_BASE + idx;
}

bool can_open_file(const std::string& path) {
    std::ifstream test(path);
    return test.is_open();
}

std::string find_dictionary_path(const std::string& defaultName) {
    if (can_open_file(defaultName)) {
        return defaultName;
    }

    char exePath[MAX_PATH] = {};
    DWORD len = GetModuleFileNameA(nullptr, exePath, MAX_PATH);
    if (len > 0 && len < MAX_PATH) {
        std::string dir(exePath, len);
        size_t slash = dir.find_last_of("\\/");
        if (slash != std::string::npos) {
            std::string besideExe = dir.substr(0, slash + 1) + defaultName;
            if (can_open_file(besideExe)) {
                return besideExe;
            }
        }
    }

    return defaultName;
}

std::shared_ptr<bgf::Player<char>> active_player(const AppState* app) {
    return (app->turnIndex == 0) ? app->player1 : app->player2;
}

bool is_auto_player(const std::shared_ptr<bgf::Player<char>>& player) {
    if (!player) return false;
    return dynamic_cast<WordAIPlayer*>(player.get()) != nullptr ||
           dynamic_cast<WordRandomPlayer*>(player.get()) != nullptr;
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
    auto active = active_player(app);
    if (!active) return "";
    if (app->hasTarget) {
        return active->get_name() + " -> Cell (" + std::to_string(app->targetR) + "," +
               std::to_string(app->targetC) + "): pick a letter A-Z";
    }
    return active->get_name() + "'s turn - click an empty cell, then pick a letter A-Z";
}

void sync_board_ui(AppState* app) {
    if (!app || !app->board) return;
    auto matrix = app->board->get_board_matrix();

    auto active = active_player(app);
    bool humanTurn = !app->gameOver && !is_auto_player(active);

    for (int r = 0; r < 3; ++r) {
        for (int c = 0; c < 3; ++c) {
            HWND btn = app->cellButtons[r][c];
            if (!btn) continue;

            char ch = matrix[r][c];
            std::string label;
            if (ch != ' ') {
                label = std::string(1, ch);
            } else if (humanTurn && app->hasTarget && app->targetR == r && app->targetC == c) {
                label = "?";
            }

            SetWindowTextA(btn, label.c_str());
            EnableWindow(btn, (humanTurn && ch == ' ') ? TRUE : FALSE);
        }
    }

    for (int i = 0; i < 26; ++i) {
        HWND lBtn = app->letterButtons[i];
        if (!lBtn) continue;
        EnableWindow(lBtn, (humanTurn && app->hasTarget) ? TRUE : FALSE);
    }
}

bool check_game_end(AppState* app, const std::shared_ptr<bgf::Player<char>>& lastPlayer) {
    if (app->board->is_win(*lastPlayer)) {
        app->gameOver = true;
        clear_target(app);
        set_status(app, lastPlayer->get_name() + " formed a valid word and wins! Click Reset.");
        sync_board_ui(app);
        return true;
    }
    if (app->board->is_draw(*lastPlayer)) {
        app->gameOver = true;
        clear_target(app);
        set_status(app, "Draw game! No valid word formed. Click Reset to play again.");
        sync_board_ui(app);
        return true;
    }
    return false;
}

void run_ai_turn_if_needed(AppState* app) {
    if (!app || app->gameOver || !app->board) return;

    while (!app->gameOver) {
        auto active = active_player(app);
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

    app->dictPath = find_dictionary_path("dic.txt");
    bool dictOk = can_open_file(app->dictPath);

    app->board = std::make_unique<WordBoard>(app->dictPath);
    app->turnIndex = 0;
    app->gameOver = !dictOk;
    clear_target(app);

    switch (app->mode) {
    case GameMode::PvP:
        app->player1 = std::make_shared<bgf::Player<char>>("Player 1", ' ', bgf::PlayerType::HUMAN);
        app->player2 = std::make_shared<bgf::Player<char>>("Player 2", ' ', bgf::PlayerType::HUMAN);
        break;
    case GameMode::PvAI:
        app->player1 = std::make_shared<bgf::Player<char>>("Player 1", ' ', bgf::PlayerType::HUMAN);
        app->player2 = std::make_shared<WordAIPlayer>("Word AI");
        break;
    case GameMode::AIvP:
        app->player1 = std::make_shared<WordAIPlayer>("Word AI");
        app->player2 = std::make_shared<bgf::Player<char>>("Player 2", ' ', bgf::PlayerType::HUMAN);
        break;
    case GameMode::PvRandom:
        app->player1 = std::make_shared<bgf::Player<char>>("Player 1", ' ', bgf::PlayerType::HUMAN);
        app->player2 = std::make_shared<WordRandomPlayer>("Random Computer");
        break;
    }

    app->player1->set_board_ptr(app->board.get());
    app->player2->set_board_ptr(app->board.get());

    sync_board_ui(app);
    if (!dictOk) {
        set_status(app, "Could not open dic.txt (" + app->dictPath + "). Place dic.txt next to the .exe and click Reset.");
        return;
    }

    set_status(app, make_turn_prompt(app));
    run_ai_turn_if_needed(app);
}

void handle_cell_click(AppState* app, int r, int c) {
    if (!app || app->gameOver || !app->board) return;

    auto active = active_player(app);
    if (is_auto_player(active)) return;
    if (app->board->get_cell(r, c) != ' ') return;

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

void handle_letter_click(AppState* app, char letter) {
    if (!app || app->gameOver || !app->board || !app->hasTarget) return;

    auto active = active_player(app);
    if (is_auto_player(active)) return;

    bgf::Move<char> move(app->targetR, app->targetC, static_cast<char>(std::toupper(static_cast<unsigned char>(letter))));
    if (!app->board->update_board(move)) {
        set_status(app, "Move rejected: check that dic.txt loaded and cell (" +
                       std::to_string(app->targetR) + "," + std::to_string(app->targetC) + ") is empty.");
        return;
    }

    clear_target(app);

    if (check_game_end(app, active)) {
        return;
    }

    app->turnIndex = 1 - app->turnIndex;
    sync_board_ui(app);
    set_status(app, make_turn_prompt(app));

    run_ai_turn_if_needed(app);
}

LRESULT CALLBACK WordWndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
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

        app->letterFont = CreateFontA(
            -15, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
            DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
            CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_SWISS, "Segoe UI");

        app->modePvP = CreateWindowA("BUTTON", "Human vs Human",
            WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
            16, 15, 118, 32, hwnd, reinterpret_cast<HMENU>(BTN_PVP), cs->hInstance, nullptr);

        app->modePvAI = CreateWindowA("BUTTON", "Human vs AI",
            WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
            140, 15, 118, 32, hwnd, reinterpret_cast<HMENU>(BTN_PVAI), cs->hInstance, nullptr);

        app->modeAIvP = CreateWindowA("BUTTON", "AI vs Human",
            WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
            264, 15, 118, 32, hwnd, reinterpret_cast<HMENU>(BTN_AIVP), cs->hInstance, nullptr);

        app->modePvRandom = CreateWindowA("BUTTON", "vs Random",
            WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
            388, 15, 108, 32, hwnd, reinterpret_cast<HMENU>(BTN_PVRANDOM), cs->hInstance, nullptr);

        app->resetBtn = CreateWindowA("BUTTON", "Reset",
            WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
            502, 15, 68, 32, hwnd, reinterpret_cast<HMENU>(BTN_RESET), cs->hInstance, nullptr);

        app->statusLabel = CreateWindowA("STATIC", "",
            WS_CHILD | WS_VISIBLE | SS_CENTERIMAGE,
            16, 56, 554, 28, hwnd, nullptr, cs->hInstance, nullptr);

        const int btnW = 76;
        const int btnH = 72;
        const int gapX = 10;
        const int gapY = 10;
        const int startX = 42;
        const int startY = 104;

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

        const int lBtnW = 38;
        const int lBtnH = 34;
        const int lGapX = 4;
        const int lGapY = 4;
        const int lStartX = 316;
        const int lStartY = 98;
        const int colsPerRow = 6;

        for (int i = 0; i < 26; ++i) {
            int lr = i / colsPerRow;
            int lc = i % colsPerRow;
            int x = lStartX + lc * (lBtnW + lGapX);
            int y = lStartY + lr * (lBtnH + lGapY);
            char ch = static_cast<char>('A' + i);
            std::string label(1, ch);
            HWND lBtn = CreateWindowA(
                "BUTTON", label.c_str(),
                WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                x, y, lBtnW, lBtnH,
                hwnd, reinterpret_cast<HMENU>(static_cast<INT_PTR>(letter_id(i))),
                cs->hInstance, nullptr);
            SendMessageA(lBtn, WM_SETFONT, reinterpret_cast<WPARAM>(app->letterFont), TRUE);
            app->letterButtons[i] = lBtn;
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
        if (id >= BTN_CELL_BASE && id < BTN_CELL_BASE + 9) {
            int offset = id - BTN_CELL_BASE;
            int r = offset / 3;
            int c = offset % 3;
            handle_cell_click(app, r, c);
            return 0;
        }
        if (id >= BTN_LETTER_BASE && id < BTN_LETTER_BASE + 26) {
            int idx = id - BTN_LETTER_BASE;
            handle_letter_click(app, static_cast<char>('A' + idx));
            return 0;
        }
        break;
    }

    case WM_DESTROY: {
        if (app) {
            if (app->uiFont) DeleteObject(app->uiFont);
            if (app->boardFont) DeleteObject(app->boardFont);
            if (app->letterFont) DeleteObject(app->letterFont);
        }
        PostQuitMessage(0);
        return 0;
    }
    }

    return DefWindowProcA(hwnd, msg, wParam, lParam);
}

} // namespace

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE, LPSTR, int nCmdShow) {
    const char* kClassName = "WordTicTacToeWin32Class";

    WNDCLASSEXA wc = {};
    wc.cbSize = sizeof(wc);
    wc.lpfnWndProc = WordWndProc;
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
        "Word X-O (Win32)",
        WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX,
        CW_USEDEFAULT, CW_USEDEFAULT, 595, 365,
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