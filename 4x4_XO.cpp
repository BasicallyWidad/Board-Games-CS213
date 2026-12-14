#include "4x4_XO.h"
#include <algorithm>
#include <iostream>
#include <limits>

// ==================== XOBoard ====================

XO4x4Board::XO4x4Board()
    : bgf::Board<char>(4, 4, BLANK) {

        board[0][0] = 'O';
        board[0][1] = 'X';
        board[0][2] = 'O';
        board[0][3] = 'X';
        board[3][0] = 'X';
        board[3][1] = 'O';
        board[3][2] = 'X';
        board[3][3] = 'O';

}

bool XO4x4Board::update_board(const bgf::Move<char>& move) {

    if (!move.has_origin()) {
        return false;
    }
    
    int x_coord = *move.get_from_x();
    int y_coord = *move.get_from_y();
    int x = move.get_x();
    int y = move.get_y();
    char sym = move.get_symbol();

    if (!in_bounds(x, y) || board[x][y] != BLANK || !in_bounds(x_coord, y_coord) || board[x_coord][y_coord] != sym ) {
        return false;
    }

    if (std::abs(x - x_coord) + std::abs(y - y_coord) != 1) {
        return false;
    }

    board[x_coord][y_coord] = BLANK;
    board[x][y] = sym;


    return true;
}

bool XO4x4Board::undo_move(const bgf::Move<char>& move) {
    return false;
}

bool XO4x4Board::is_win(const bgf::Player<char>& player) const {
    char s = player.get_symbol();

    for (int i = 0; i < 4; ++i) {
        if ((board[i][0] == s && board[i][1] == s && board[i][2] == s) ||
            (board[0][i] == s && board[1][i] == s && board[2][i] == s) ||
            (board[1][i] == s && board[2][i] == s && board[3][i] == s) ||
            (board[i][1] == s && board[i][2] == s && board[i][3] == s)) {
            return true;
        }
    }

    return (board[0][0] == s && board[1][1] == s && board[2][2] == s) ||
        (board[0][2] == s && board[1][1] == s && board[2][0] == s) ||
        (board[0][1] == s && board[1][2] == s && board[2][3] == s) ||
        (board[0][3] == s && board[1][2] == s && board[2][1] == s) ||
        (board[1][0] == s && board[2][1] == s && board[3][2] == s) ||
        (board[1][2] == s && board[2][1] == s && board[3][0] == s) ||
        (board[1][1] == s && board[2][2] == s && board[3][3] == s) ||
        (board[1][3] == s && board[2][2] == s && board[3][1] == s);
}

bool XO4x4Board::is_draw(const bgf::Player<char>& player) const {
    return false;
}

std::unique_ptr<bgf::Board<char>> XO4x4Board::clone() const {
    return std::make_unique<XO4x4Board>(*this);
}

std::vector<bgf::Move<char>> XO4x4Board::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;
    moves.reserve(12 - n_moves);

    for (int i = 0; i < rows; ++i) {
        for (int j = 0; j < columns; ++j) {
            if (board[i][j] == BLANK) {
                if (i > 0 && board[i - 1][j] == symbol) {
                    moves.emplace_back(i, j, symbol, std::make_pair(i - 1, j));
                }
                if (i + 1 < rows && board[i + 1][j] == symbol) {
                    moves.emplace_back(i, j, symbol, std::make_pair(i + 1, j));
                }
                if (j > 0 && board[i][j - 1] == symbol) {
                    moves.emplace_back(i, j, symbol, std::make_pair(i, j - 1));
                }
                if (j + 1 < columns && board[i][j + 1] == symbol) {
                    moves.emplace_back(i, j, symbol, std::make_pair(i, j + 1));
                }
            }
        }
    }
    return moves;
}


// ==================== XOConsoleUI ====================

XO4x4ConsoleUI::XO4x4ConsoleUI()
    : bgf::ConsoleUI<char>(3) {
}

std::array<std::shared_ptr<bgf::Player<char>>, 2> XO4x4ConsoleUI::setup_players() {
    auto create_player = [this](const std::string& label, char symbol) -> std::shared_ptr<bgf::Player<char>> {
        std::string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label);

        switch (type) {
        case bgf::PlayerType::RANDOM:
            return std::make_shared<bgf::RandomPlayer<char>>(name, symbol);
        case bgf::PlayerType::AI:
            std::cout << "No AI is available for this game. A computer player was used instead.\n";
            return std::make_shared<bgf::RandomPlayer<char>>(name, symbol);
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

std::optional<bgf::Move<char>> XO4x4ConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int x, y, x_coord, y_coord;
    std::cout << "\n" << player.get_name() << " (" << player.get_symbol()
        << "), enter target coords x and y, followed by coords of the origin of the piece you would like to move (0 to 3): ";

    while (!(std::cin >> x >> y >> x_coord >> y_coord) || x < 0 || x > 3 || y < 0 || y > 3 || x_coord < 0 || x_coord > 3 || y_coord < 0 || y_coord > 3) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Invalid input. Please enter two numbers between 0 and 3: ";
    }

    return bgf::Move<char>(x, y, player.get_symbol(), std::make_pair(x_coord, y_coord));
}