#include "pyramid_XO.h"
#include <algorithm>
#include <iostream>
#include <limits>
#include <iomanip>
#include <utility>

// ==================== XOBoard ====================

pyramidBoard::pyramidBoard()
    : bgf::Board<char>(3, 5, BLANK) {

}

bool pyramidBoard::update_board(const bgf::Move<char>& move) {

    int x = move.get_x();
    int y = move.get_y();
    char sym = move.get_symbol();

    if (!in_bounds(x, y) || !((x == 0 && y == 2) || (x == 1 && y >= 1 && y <= 3) || (x == 2 && y >= 0 && y <= 4)) || board[x][y] != BLANK) {
        return false;
    }

    board[x][y] = sym;
    n_moves++;

    return true;
}

bool pyramidBoard::undo_move(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();
    char sym = move.get_symbol();

    if (!in_bounds(x, y) || n_moves <= 0 || board[x][y] != sym) {
        return false;
    }

    board[x][y] = BLANK;
    n_moves--;
    return true;
}

bool pyramidBoard::is_win(const bgf::Player<char>& player) const {
    char s = player.get_symbol();


    return (board[0][2] == s && board[1][2] == s && board[2][2] == s) ||
        (board[1][1] == s && board[1][2] == s && board[1][3] == s) ||
        (board[2][0] == s && board[2][1] == s && board[2][2] == s) ||
        (board[2][1] == s && board[2][2] == s && board[2][3] == s) ||
        (board[2][2] == s && board[2][3] == s && board[2][4] == s) ||
        (board[0][2] == s && board[1][1] == s && board[2][0] == s) ||
        (board[0][2] == s && board[1][3] == s && board[2][4] == s);
}

bool pyramidBoard::is_draw(const bgf::Player<char>& player) const {
    return n_moves == 9 && !is_win(player);
}

std::unique_ptr<bgf::Board<char>> pyramidBoard::clone() const {
    return std::make_unique<pyramidBoard>(*this);
}

std::vector<bgf::Move<char>> pyramidBoard::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;
    moves.reserve(9 - n_moves);

    for (int x = 0; x < rows; ++x) {
        for (int y = 0; y < columns; ++y) {
            if (((x == 0 && y == 2) || (x == 1 && y >= 1 && y <= 3) || (x == 2 && y >= 0 && y <= 4)) && board[x][y] == BLANK) {
                moves.emplace_back(x, y, symbol);
            }
        }
    }
    return moves;
}


// ==================== pyramidMinimaxPlayer ====================

pyramidMinimaxPlayer::pyramidMinimaxPlayer(std::string name, char symbol)
    : bgf::Player<char>(std::move(name), symbol, bgf::PlayerType::AI) {
}

char pyramidMinimaxPlayer::opponent_symbol() const {
    return (this->symbol == 'X') ? 'O' : 'X';
}

int pyramidMinimaxPlayer::minimax(bgf::Board<char>& sim_board, int depth, bool is_maximizing) const {
    bgf::Player<char> self_probe(this->name, this->symbol, bgf::PlayerType::AI);
    bgf::Player<char> opp_probe("Opponent", opponent_symbol(), bgf::PlayerType::HUMAN);

    if (sim_board.is_win(self_probe)) return 10 - depth;
    if (sim_board.is_win(opp_probe)) return depth - 10;
    if (sim_board.is_draw(self_probe)) return 0;

    if (is_maximizing) {
        int best_score = std::numeric_limits<int>::min();
        for (const auto& move : sim_board.get_valid_moves(this->symbol)) {
            if (!sim_board.update_board(move)) continue;
            int score = minimax(sim_board, depth + 1, false);
            sim_board.undo_move(move);
            best_score = std::max(best_score, score);
        }
        return (best_score == std::numeric_limits<int>::min()) ? 0 : best_score;
    } else {
        int best_score = std::numeric_limits<int>::max();
        for (const auto& move : sim_board.get_valid_moves(opponent_symbol())) {
            if (!sim_board.update_board(move)) continue;
            int score = minimax(sim_board, depth + 1, true);
            sim_board.undo_move(move);
            best_score = std::min(best_score, score);
        }
        return (best_score == std::numeric_limits<int>::max()) ? 0 : best_score;
    }
}

std::optional<bgf::Move<char>> pyramidMinimaxPlayer::choose_move() {
    const bgf::Board<char>* current_board = this->get_board_ptr();
    if (!current_board) return std::nullopt;

    std::unique_ptr<bgf::Board<char>> sim_board = current_board->clone();
    if (!sim_board) return std::nullopt;

    std::vector<bgf::Move<char>> candidates = sim_board->get_valid_moves(this->symbol);
    if (candidates.empty()) return std::nullopt;

    int best_score = std::numeric_limits<int>::min();
    std::optional<bgf::Move<char>> best_move = std::nullopt;

    for (const auto& move : candidates) {
        if (!sim_board->update_board(move)) continue;
        int score = minimax(*sim_board, 0, false);
        sim_board->undo_move(move);

        if (score > best_score) {
            best_score = score;
            best_move = move;
        }
    }

    return best_move;
}

// ==================== XOConsoleUI ====================

pyramidConsoleUI::pyramidConsoleUI()
    : bgf::ConsoleUI<char>(3) {
}

std::array<std::shared_ptr<bgf::Player<char>>, 2> pyramidConsoleUI::setup_players() {
    auto create_player = [this](const std::string& label, char symbol) -> std::shared_ptr<bgf::Player<char>> {
        std::string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label);

        switch (type) {
        case bgf::PlayerType::RANDOM:
            return std::make_shared<bgf::RandomPlayer<char>>(name, symbol);
        case bgf::PlayerType::AI:
            return std::make_shared<pyramidMinimaxPlayer>(name, symbol);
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

std::optional<bgf::Move<char>> pyramidConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int x, y;
    std::cout << "\n" << player.get_name() << " (" << player.get_symbol()
        << "), enter target coords x and y: ";

    while (!(std::cin >> x >> y) || x < 0 || x > 2 || y < 0 || y > 4) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Invalid input. Please enter two numbers that are the coodinates of an empty cell: ";
    }

    return bgf::Move<char>(x, y, player.get_symbol());
}



void pyramidConsoleUI::display_board_matrix(const std::vector<std::vector<char>>& matrix) const {
    if (matrix.empty() || matrix[0].empty()) return;

    int rows = static_cast<int>(matrix.size());
    int cols = static_cast<int>(matrix[0].size());
    int width = cell_width + 2;

    std::cout << "\n     ";
    for (int y = 0; y < cols; ++y) {
        std::cout << std::setw(width) << y;
    }
    std::cout << "\n";

    for (int x = 0; x < rows; ++x) {
        std::cout << std::setw(2) << x << "   ";
        for (int y = 0; y < cols; ++y) {
            if ((x == 0 && y == 2) || (x == 1 && y >= 1 && y <= 3) || (x == 2 && y >= 0 && y <= 4)) {
                std::cout << "|" << std::setw(cell_width) << matrix[x][y] << "|";
            } else {
                std::cout << std::string(width, ' ');
            }
        }
        std::cout << "\n";
        if (x + 1 < rows) {
            std::cout << "     " << std::string(cols * width, '-') << "\n";
        }
    }
    std::cout << std::endl;
}