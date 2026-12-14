#include "Four_in_a_row.h"

#include <algorithm>
#include <cstdlib>
#include <limits>

using namespace bgf;

FourInRow_Board::FourInRow_Board() : Board<char>(ROWS, COLS, BLANK) {}

int FourInRow_Board::lowest_empty_row(int col) const {
    if (col < 0 || col >= columns) return -1;
    for (int r = rows - 1; r >= 0; --r)
        if (board[r][col] == BLANK) return r;
    return -1;
}

bool FourInRow_Board::is_full() const {
    return n_moves == rows * columns;
}

bool FourInRow_Board::update_board(const Move<char>& move) {
    char s = move.get_symbol();
    if (s != 'X' && s != 'O') return false;

    int col = move.get_y();
    int row = lowest_empty_row(col);
    if (row == -1) return false; 

    board[row][col] = s;
    ++n_moves;
    return true;
}

bool FourInRow_Board::undo_move(const Move<char>& move) {
    int x = move.get_x(), y = move.get_y();
    if (!in_bounds(x, y) || board[x][y] != move.get_symbol()) return false;

    board[x][y] = BLANK;
    --n_moves;
    return true;
}

bool FourInRow_Board::has_four(char symbol) const {
    static const int dirs[4][2] = { {0, 1}, {1, 0}, {1, 1}, {1, -1} };

    for (int i = 0; i < rows; ++i) {
        for (int j = 0; j < columns; ++j) {
            if (board[i][j] != symbol) continue;
            for (const auto& d : dirs) {
                int ei = i + 3 * d[0], ej = j + 3 * d[1];
                if (!in_bounds(ei, ej)) continue;

                int k = 1;
                while (k < 4 && board[i + k * d[0]][j + k * d[1]] == symbol) ++k;
                if (k == 4) return true;
            }
        }
    }
    return false;
}

bool FourInRow_Board::is_win(const Player<char>& player) const {
    return has_four(player.get_symbol());
}

bool FourInRow_Board::is_draw(const Player<char>& player) const {
    return is_full() && !has_four('X') && !has_four('O');
}

std::unique_ptr<Board<char>> FourInRow_Board::clone() const {
    return std::make_unique<FourInRow_Board>(*this);
}

std::vector<Move<char>> FourInRow_Board::get_valid_moves(char symbol) const {
    std::vector<Move<char>> moves;
    for (int c = 0; c < columns; ++c) {
        int r = lowest_empty_row(c);
        if (r != -1) moves.emplace_back(r, c, symbol);
    }
    return moves;
}

FourInRow_AIPlayer::FourInRow_AIPlayer(std::string name, char symbol, int depth)
    : Player<char>(name, symbol, PlayerType::AI), depth_limit(depth) {}

int FourInRow_AIPlayer::evaluate(const FourInRow_Board& b, char me) const {
    char opp = (me == 'X') ? 'O' : 'X';
    static const int dirs[4][2] = { {0, 1}, {1, 0}, {1, 1}, {1, -1} };
    int score = 0;

    for (int i = 0; i < b.get_rows(); ++i) {
        for (int j = 0; j < b.get_columns(); ++j) {
            if (b.get_cell(i, j) == me && j == b.get_columns() / 2) score += 3;

            for (const auto& d : dirs) {
                int ei = i + 3 * d[0], ej = j + 3 * d[1];
                if (!b.in_bounds(ei, ej)) continue;

                int mine = 0, theirs = 0;
                for (int k = 0; k < 4; ++k) {
                    char c = b.get_cell(i + k * d[0], j + k * d[1]);
                    if (c == me) ++mine;
                    else if (c == opp) ++theirs;
                }
                if (theirs == 0) score += (mine == 3) ? 50 : (mine == 2) ? 10 : (mine == 1) ? 1 : 0;
                if (mine == 0) score -= (theirs == 3) ? 50 : (theirs == 2) ? 10 : (theirs == 1) ? 1 : 0;
            }
        }
    }
    return score;
}

int FourInRow_AIPlayer::minimax(FourInRow_Board& b, int depth, char mover, char me, int alpha, int beta) {
    char opp = (me == 'X') ? 'O' : 'X';
    const int WIN = 100000;

    if (b.has_four(me))  return WIN + depth;  
    if (b.has_four(opp)) return -(WIN + depth);
    if (b.is_full())     return 0;
    if (depth == 0)      return evaluate(b, me);

    std::vector<Move<char>> moves = b.get_valid_moves(mover);
    int center = b.get_columns() / 2;
    std::stable_sort(moves.begin(), moves.end(), [center](const Move<char>& a, const Move<char>& c) {
        return std::abs(a.get_y() - center) < std::abs(c.get_y() - center);
    });

    char next = (mover == 'X') ? 'O' : 'X';
    bool maximizing = (mover == me);
    int best = maximizing ? std::numeric_limits<int>::min()
                          : std::numeric_limits<int>::max();

    for (const auto& m : moves) {
        b.update_board(m);
        int val = minimax(b, depth - 1, next, me, alpha, beta);
        b.undo_move(m);

        if (maximizing) {
            best = std::max(best, val);
            alpha = std::max(alpha, best);
        } else {
            best = std::min(best, val);
            beta = std::min(beta, best);
        }
        if (beta <= alpha) break;
    }
    return best;
}

std::optional<Move<char>> FourInRow_AIPlayer::choose_move() {
    const Board<char>* current = get_board_ptr();
    if (!current) return std::nullopt;

    std::unique_ptr<Board<char>> copy = current->clone();
    if (!copy) return std::nullopt;
    FourInRow_Board& b = static_cast<FourInRow_Board&>(*copy);

    char me = get_symbol();
    char opp = (me == 'X') ? 'O' : 'X';

    std::vector<Move<char>> moves = b.get_valid_moves(me);
    int center = b.get_columns() / 2;
    std::stable_sort(moves.begin(), moves.end(), [center](const Move<char>& a, const Move<char>& c) {
        return std::abs(a.get_y() - center) < std::abs(c.get_y() - center);
    });

    std::optional<Move<char>> best_move;
    int best_val = std::numeric_limits<int>::min();

    for (const auto& m : moves) {
        b.update_board(m);
        int val = minimax(b, depth_limit - 1, opp, me,
                          std::numeric_limits<int>::min(),
                          std::numeric_limits<int>::max());
        b.undo_move(m);

        if (val > best_val) {
            best_val = val;
            best_move = m;
        }
    }
    return best_move;
}

FourInRow_UI::FourInRow_UI() : ConsoleUI<char>(3) {}

std::array<std::shared_ptr<Player<char>>, 2> FourInRow_UI::setup_players() {
    std::array<std::shared_ptr<Player<char>>, 2> players;
    const char symbols[2] = { 'X', 'O' };

    for (int i = 0; i < 2; ++i) {
        std::string label = "Player " + std::to_string(i + 1) +
                            " (" + std::string(1, symbols[i]) + ")";
        std::string name = prompt_player_name(label);
        PlayerType type = prompt_player_type(label);

        if (type == PlayerType::HUMAN)
            players[i] = std::make_shared<Player<char>>(name, symbols[i], PlayerType::HUMAN);
        else if (type == PlayerType::RANDOM)
            players[i] = std::make_shared<RandomPlayer<char>>(name, symbols[i]);
        else
            players[i] = std::make_shared<FourInRow_AIPlayer>(name, symbols[i]);
    }
    return players;
}

std::optional<Move<char>> FourInRow_UI::get_human_move(const Player<char>& player) {
    int col;
    std::cout << player.get_name() << " (" << player.get_symbol()
              << "), choose a column (0-6): ";
    if (!(std::cin >> col)) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        return std::nullopt;
    }

    int row = 0;
    if (const Board<char>* b = player.get_board_ptr()) {
        for (int r = b->get_rows() - 1; r >= 0; --r) {
            if (col >= 0 && col < b->get_columns() && b->get_cell(r, col) == FourInRow_Board::BLANK) {
                row = r;
                break;
            }
        }
    }
    return Move<char>(row, col, player.get_symbol());
}