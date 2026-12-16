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
    if (!move.has_origin()) {
        return false;
    }

    int x_coord = *move.get_from_x();
    int y_coord = *move.get_from_y();
    int x = move.get_x();
    int y = move.get_y();
    char sym = move.get_symbol();

    if (!in_bounds(x, y) || !in_bounds(x_coord, y_coord)) {
        return false;
    }
    if (board[x][y] != sym || board[x_coord][y_coord] != BLANK) {
        return false;
    }

    board[x][y] = BLANK;
    board[x_coord][y_coord] = sym;
    return true;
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


// ==================== XO4x4MinimaxPlayer ====================

XO4x4MinimaxPlayer::XO4x4MinimaxPlayer(std::string name, char symbol)
    : bgf::Player<char>(std::move(name), symbol, bgf::PlayerType::AI) {
}

char XO4x4MinimaxPlayer::opponent_symbol() const {
    return (this->symbol == 'X') ? 'O' : 'X';
}

int XO4x4MinimaxPlayer::evaluate_board(const bgf::Board<char>& sim_board) const {
    auto matrix = sim_board.get_board_matrix();
    if (matrix.size() < 4 || matrix[0].size() < 4) return 0;

    char me = this->symbol;
    char opp = opponent_symbol();
    int score = 0;

    // All 3-in-a-row windows on the 4x4 grid
    const std::array<std::array<std::pair<int, int>, 3>, 24> lines = {{
        // Rows (4 rows x 2 windows)
        {{{0,0}, {0,1}, {0,2}}}, {{{0,1}, {0,2}, {0,3}}},
        {{{1,0}, {1,1}, {1,2}}}, {{{1,1}, {1,2}, {1,3}}},
        {{{2,0}, {2,1}, {2,2}}}, {{{2,1}, {2,2}, {2,3}}},
        {{{3,0}, {3,1}, {3,2}}}, {{{3,1}, {3,2}, {3,3}}},
        // Columns (4 cols x 2 windows)
        {{{0,0}, {1,0}, {2,0}}}, {{{1,0}, {2,0}, {3,0}}},
        {{{0,1}, {1,1}, {2,1}}}, {{{1,1}, {2,1}, {3,1}}},
        {{{0,2}, {1,2}, {2,2}}}, {{{1,2}, {2,2}, {3,2}}},
        {{{0,3}, {1,3}, {2,3}}}, {{{1,3}, {2,3}, {3,3}}},
        // Diagonals of length 3 (8 windows)
        {{{0,0}, {1,1}, {2,2}}}, {{{1,1}, {2,2}, {3,3}}},
        {{{0,2}, {1,1}, {2,0}}}, {{{1,2}, {2,1}, {3,0}}},
        {{{0,1}, {1,2}, {2,3}}}, {{{1,3}, {2,2}, {3,1}}},
        {{{0,3}, {1,2}, {2,1}}}, {{{1,0}, {2,1}, {3,2}}}
    }};

    for (const auto& line : lines) {
        int my_cnt = 0;
        int opp_cnt = 0;
        for (const auto& [r, c] : line) {
            char cell = matrix[r][c];
            if (cell == me) ++my_cnt;
            else if (cell == opp) ++opp_cnt;
        }
        if (my_cnt > 0 && opp_cnt == 0) {
            score += (my_cnt == 2) ? 15 : 3;
        } else if (opp_cnt > 0 && my_cnt == 0) {
            score -= (opp_cnt == 2) ? 18 : 3;
        }
    }

    return score;
}

int XO4x4MinimaxPlayer::minimax(
    bgf::Board<char>& sim_board,
    int depth,
    int alpha,
    int beta,
    bool is_maximizing) const
{
    bgf::Player<char> self_probe(this->name, this->symbol, bgf::PlayerType::AI);
    bgf::Player<char> opp_probe("Opponent", opponent_symbol(), bgf::PlayerType::HUMAN);

    if (sim_board.is_win(self_probe)) return 1000 - depth;
    if (sim_board.is_win(opp_probe)) return depth - 1000;
    if (depth >= MAX_DEPTH) return evaluate_board(sim_board);

    if (is_maximizing) {
        int best = std::numeric_limits<int>::min();
        auto moves = sim_board.get_valid_moves(this->symbol);
        if (moves.empty()) return evaluate_board(sim_board);

        for (const auto& move : moves) {
            if (!sim_board.update_board(move)) continue;
            int val = minimax(sim_board, depth + 1, alpha, beta, false);
            sim_board.undo_move(move);
            best = std::max(best, val);
            alpha = std::max(alpha, best);
            if (beta <= alpha) break;
        }
        return best;
    } else {
        int best = std::numeric_limits<int>::max();
        auto moves = sim_board.get_valid_moves(opponent_symbol());
        if (moves.empty()) return evaluate_board(sim_board);

        for (const auto& move : moves) {
            if (!sim_board.update_board(move)) continue;
            int val = minimax(sim_board, depth + 1, alpha, beta, true);
            sim_board.undo_move(move);
            best = std::min(best, val);
            beta = std::min(beta, best);
            if (beta <= alpha) break;
        }
        return best;
    }
}

std::optional<bgf::Move<char>> XO4x4MinimaxPlayer::choose_move() {
    const bgf::Board<char>* current_board = this->get_board_ptr();
    if (!current_board) return std::nullopt;

    std::unique_ptr<bgf::Board<char>> sim_board = current_board->clone();
    if (!sim_board) return std::nullopt;

    auto candidates = sim_board->get_valid_moves(this->symbol);
    if (candidates.empty()) return std::nullopt;

    int best_score = std::numeric_limits<int>::min();
    std::optional<bgf::Move<char>> best_move = std::nullopt;
    int alpha = std::numeric_limits<int>::min();
    int beta = std::numeric_limits<int>::max();

    for (const auto& move : candidates) {
        if (!sim_board->update_board(move)) continue;
        int score = minimax(*sim_board, 0, alpha, beta, false);
        sim_board->undo_move(move);

        if (score > best_score) {
            best_score = score;
            best_move = move;
        }
        alpha = std::max(alpha, best_score);
    }

    return best_move;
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
            return std::make_shared<XO4x4MinimaxPlayer>(name, symbol);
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