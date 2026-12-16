#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

#include <array>
#include <string>
#include <vector>

namespace {

struct GameEntry {
    int id;
    const char* title;
    const char* guiExe;
};

constexpr int BTN_EXIT = 999;

const std::array<GameEntry, 11> kGames = {{
    {101, "1. Infinity X-O (3x3)",     "win32_infinity.exe"},
    {102, "2. Numerical X-O (3x3)",    "win32_numerical.exe"},
    {103, "3. Memory X-O (3x3)",       "win32_memory.exe"},
    {104, "4. SUS (3x3)",              "win32_sus.exe"},
    {105, "5. Four in a Row (6x7)",    "win32_four_in_row.exe"},
    {106, "6. 5x5 X-O (5x5)",          "win32_five_by_five.exe"},
    {107, "7. Word X-O (3x3)",         "win32_word.exe"},
    {108, "8. Misere X-O (3x3)",       "win32_misere.exe"},
    {109, "9. Diamond X-O (5x5)",      "win32_diamond.exe"},
    {110, "10. 4x4 X-O (4x4)",         "win32_4x4.exe"},
    {111, "11. Pyramid X-O (5x5)",     "win32_pyramid.exe"}
}};

struct LauncherState {
    HWND hwnd = nullptr;
    HWND headerLabel = nullptr;
    HWND statusLabel = nullptr;
    HWND exitBtn = nullptr;
    std::vector<HWND> gameButtons;
    HFONT titleFont = nullptr;
    HFONT uiFont = nullptr;
    std::string exeDir;
};

std::string get_exe_directory() {
    char buf[MAX_PATH] = {};
    DWORD len = GetModuleFileNameA(nullptr, buf, MAX_PATH);
    if (len == 0 || len >= MAX_PATH) {
        return ".";
    }
    std::string path(buf, len);
    size_t pos = path.find_last_of("\\/");
    if (pos == std::string::npos) {
        return ".";
    }
    return path.substr(0, pos);
}

bool file_exists(const std::string& path) {
    DWORD attrs = GetFileAttributesA(path.c_str());
    return (attrs != INVALID_FILE_ATTRIBUTES) && ((attrs & FILE_ATTRIBUTE_DIRECTORY) == 0);
}

void set_status(LauncherState* state, const std::string& msg) {
    if (state && state->statusLabel) {
        SetWindowTextA(state->statusLabel, msg.c_str());
    }
}

bool start_process_simple(const std::string& exePath, const std::string& workDir) {
    std::string cmdLine = "\"" + exePath + "\"";
    std::vector<char> mutableCmd(cmdLine.begin(), cmdLine.end());
    mutableCmd.push_back('\0');

    STARTUPINFOA si = {};
    si.cb = sizeof(si);
    PROCESS_INFORMATION pi = {};

    BOOL ok = CreateProcessA(
        exePath.c_str(),
        mutableCmd.data(),
        nullptr,
        nullptr,
        FALSE,
        0,
        nullptr,
        workDir.c_str(),
        &si,
        &pi);

    if (!ok) {
        return false;
    }

    CloseHandle(pi.hThread);
    CloseHandle(pi.hProcess);
    return true;
}

void launch_game(LauncherState* state, int gameIndex) {
    if (!state || gameIndex < 0 || gameIndex >= static_cast<int>(kGames.size())) {
        return;
    }

    const GameEntry& game = kGames[gameIndex];
    std::string guiFullPath = state->exeDir + "\\" + game.guiExe;

    if (!file_exists(guiFullPath)) {
        set_status(state, std::string("Not found: ") + guiFullPath);
        return;
    }

    if (start_process_simple(guiFullPath, state->exeDir)) {
        set_status(state, std::string("Launched ") + game.guiExe);
    } else {
        set_status(state, std::string("Failed to launch ") + game.guiExe);
    }
}

LRESULT CALLBACK LauncherWndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    LauncherState* state = reinterpret_cast<LauncherState*>(GetWindowLongPtrA(hwnd, GWLP_USERDATA));

    switch (msg) {
    case WM_CREATE: {
        auto* cs = reinterpret_cast<CREATESTRUCTA*>(lParam);
        state = static_cast<LauncherState*>(cs->lpCreateParams);
        state->hwnd = hwnd;
        state->exeDir = get_exe_directory();
        SetWindowLongPtrA(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(state));

        state->titleFont = CreateFontA(
            -20, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
            DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
            CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_SWISS, "Segoe UI");

        state->uiFont = CreateFontA(
            -15, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
            DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
            CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_SWISS, "Segoe UI");

        state->headerLabel = CreateWindowA(
            "STATIC", "FCAI Board Games Menu",
            WS_CHILD | WS_VISIBLE | SS_CENTERIMAGE,
            24, 14, 520, 30, hwnd, nullptr, cs->hInstance, nullptr);
        SendMessageA(state->headerLabel, WM_SETFONT, reinterpret_cast<WPARAM>(state->titleFont), TRUE);

        const int colW = 250;
        const int btnH = 38;
        const int gapX = 20;
        const int gapY = 10;
        const int startX = 24;
        const int startY = 54;

        state->gameButtons.reserve(kGames.size());
        for (size_t i = 0; i < kGames.size(); ++i) {
            int col = static_cast<int>(i) / 6;
            int row = static_cast<int>(i) % 6;
            int x = startX + col * (colW + gapX);
            int y = startY + row * (btnH + gapY);

            HWND btn = CreateWindowA(
                "BUTTON", kGames[i].title,
                WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                x, y, colW, btnH,
                hwnd, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kGames[i].id)),
                cs->hInstance, nullptr);
            SendMessageA(btn, WM_SETFONT, reinterpret_cast<WPARAM>(state->uiFont), TRUE);
            state->gameButtons.push_back(btn);
        }

        int exitX = startX + 1 * (colW + gapX);
        int exitY = startY + 5 * (btnH + gapY);
        state->exitBtn = CreateWindowA(
            "BUTTON", "0. Exit",
            WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
            exitX, exitY, colW, btnH,
            hwnd, reinterpret_cast<HMENU>(BTN_EXIT), cs->hInstance, nullptr);
        SendMessageA(state->exitBtn, WM_SETFONT, reinterpret_cast<WPARAM>(state->uiFont), TRUE);

        state->statusLabel = CreateWindowA(
            "STATIC", "Select a game to launch.",
            WS_CHILD | WS_VISIBLE | SS_CENTERIMAGE,
            24, 356, 520, 26, hwnd, nullptr, cs->hInstance, nullptr);
        SendMessageA(state->statusLabel, WM_SETFONT, reinterpret_cast<WPARAM>(state->uiFont), TRUE);

        return 0;
    }

    case WM_COMMAND: {
        if (!state) break;
        int id = LOWORD(wParam);

        if (id == BTN_EXIT) {
            DestroyWindow(hwnd);
            return 0;
        }

        for (size_t i = 0; i < kGames.size(); ++i) {
            if (kGames[i].id == id) {
                launch_game(state, static_cast<int>(i));
                return 0;
            }
        }
        break;
    }

    case WM_DESTROY: {
        if (state) {
            if (state->titleFont) DeleteObject(state->titleFont);
            if (state->uiFont) DeleteObject(state->uiFont);
        }
        PostQuitMessage(0);
        return 0;
    }
    }

    return DefWindowProcA(hwnd, msg, wParam, lParam);
}

} // namespace

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE, LPSTR, int nCmdShow) {
    const char* kClassName = "FCAIBoardGamesLauncherClass";

    WNDCLASSEXA wc = {};
    wc.cbSize = sizeof(wc);
    wc.lpfnWndProc = LauncherWndProc;
    wc.hInstance = hInstance;
    wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
    wc.hbrBackground = reinterpret_cast<HBRUSH>(COLOR_WINDOW);
    wc.lpszClassName = kClassName;

    if (!RegisterClassExA(&wc)) {
        return 1;
    }

    LauncherState state;
    HWND hwnd = CreateWindowExA(
        0,
        kClassName,
        "FCAI Board Games Menu (Win32)",
        WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX,
        CW_USEDEFAULT, CW_USEDEFAULT, 575, 430,
        nullptr, nullptr, hInstance, &state);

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