#include "Infinity_XO_Game.h"
#include <algorithm>
#include <iostream>
#include <limits>

// ==================== XOBoard ====================

XOBoard::XOBoard()
    : bgf::Board<char>(3, 3, BLANK) {

}

bool XOBoard::update_board(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();
    char sym = move.get_symbol();

    if (!in_bounds(x, y) || board[x][y] != BLANK) {
        return false;
    }

    std::deque<bgf::Move<char>>& player_marks = (sym == 'X') ? x_marks : o_marks;

    if (static_cast<int>(player_marks.size()) >= MAX_MARKS_PER_PLAYER) {
        bgf::Move<char> oldest = player_marks.front();
        board[oldest.get_x()][oldest.get_y()] = BLANK;
        player_marks.pop_front();
    }

    board[x][y] = sym;
    player_marks.push_back(move);
    n_moves = static_cast<int>(x_marks.size() + o_marks.size());

    return true;
}

bool XOBoard::undo_move(const bgf::Move<char>& move) {
    return false;
}

bool XOBoard::is_win(const bgf::Player<char>& player) const {
    char s = player.get_symbol();

    for (int i = 0; i < 3; ++i) {
        if ((board[i][0] == s && board[i][1] == s && board[i][2] == s) ||
            (board[0][i] == s && board[1][i] == s && board[2][i] == s)) {
            return true;
        }
    }

    return (board[0][0] == s && board[1][1] == s && board[2][2] == s) ||
        (board[0][2] == s && board[1][1] == s && board[2][0] == s);
}

bool XOBoard::is_draw(const bgf::Player<char>& player) const {
    return false;
}

std::unique_ptr<bgf::Board<char>> XOBoard::clone() const {
    return std::make_unique<XOBoard>(*this);
}

std::vector<bgf::Move<char>> XOBoard::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;
    moves.reserve(9 - n_moves);

    for (int i = 0; i < rows; ++i) {
        for (int j = 0; j < columns; ++j) {
            if (board[i][j] == BLANK) {
                moves.emplace_back(i, j, symbol);
            }
        }
    }
    return moves;
}


// ==================== XOConsoleUI ====================

XOConsoleUI::XOConsoleUI()
    : bgf::ConsoleUI<char>(3) {
}

std::array<std::shared_ptr<bgf::Player<char>>, 2> XOConsoleUI::setup_players() {
    auto create_player = [this](const std::string& label, char symbol) -> std::shared_ptr<bgf::Player<char>> {
        std::string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label);

        switch (type) {
        case bgf::PlayerType::RANDOM:
            return std::make_shared<bgf::RandomPlayer<char>>(name, symbol);
        case bgf::PlayerType::AI:
            std::cout << "No AI is available for this game. Defaulting to Human player.\n";
            return std::make_shared<bgf::Player<char>>(name, symbol, bgf::PlayerType::HUMAN);
        case bgf::PlayerType::HUMAN:
        default:
            return std::make_shared<bgf::Player<char>>(name, symbol, bgf::PlayerType::HUMAN);
        }
        };

    return {
        create_player("Player X", 'X'),
        create_player("Player O", 'O')
    };
}

std::optional<bgf::Move<char>> XOConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int x, y;
    std::cout << "\n" << player.get_name() << " (" << player.get_symbol()
        << "), enter x and y (0 to 2): ";

    while (!(std::cin >> x >> y) || x < 0 || x > 2 || y < 0 || y > 2) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Invalid input. Please enter two numbers between 0 and 2: ";
    }

    return bgf::Move<char>(x, y, player.get_symbol());
}