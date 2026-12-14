#include "SUS.h"

#include <algorithm>
#include <limits>

using namespace bgf;

SUS_Board::SUS_Board() : Board<char>(3, 3, BLANK) {}

int& SUS_Board::score_ref(char symbol) {
    return (symbol == 'S') ? score_S : score_U;
}

int SUS_Board::get_score(char symbol) const {
    return (symbol == 'S') ? score_S : score_U;
}

bool SUS_Board::is_full() const {
    return n_moves == rows * columns;
}

int SUS_Board::count_sus_through(int x, int y) const {
    static const int dirs[4][2] = { {0, 1}, {1, 0}, {1, 1}, {1, -1} };
    int count = 0;

    for (const auto& d : dirs) {
        // The cell (x, y) can be the 1st, 2nd or 3rd letter of the triple
        for (int k = 0; k < 3; ++k) {
            int sx = x - k * d[0], sy = y - k * d[1];             // start
            int ex = sx + 2 * d[0], ey = sy + 2 * d[1];           // end
            if (!in_bounds(sx, sy) || !in_bounds(ex, ey)) continue;

            if (board[sx][sy] == 'S' &&
                board[sx + d[0]][sy + d[1]] == 'U' &&
                board[ex][ey] == 'S')
                ++count;
        }
    }
    return count;
}

bool SUS_Board::update_board(const Move<char>& move) {
    int x = move.get_x(), y = move.get_y();
    char s = move.get_symbol();

    if (s != 'S' && s != 'U') return false;
    if (!in_bounds(x, y)) return false;
    if (board[x][y] != BLANK) return false;

    board[x][y] = s;
    ++n_moves;
    score_ref(s) += count_sus_through(x, y);
    return true;
}

bool SUS_Board::undo_move(const Move<char>& move) {
    int x = move.get_x(), y = move.get_y();
    char s = move.get_symbol();

    if (!in_bounds(x, y) || board[x][y] != s) return false;

    score_ref(s) -= count_sus_through(x, y); // count while the cell is still filled
    board[x][y] = BLANK;
    --n_moves;
    return true;
}

bool SUS_Board::is_win(const Player<char>& player) const {
    if (!is_full()) return false;
    char me = player.get_symbol();
    char opp = (me == 'S') ? 'U' : 'S';
    return get_score(me) > get_score(opp);
}

bool SUS_Board::is_lose(const Player<char>& player) const {
    if (!is_full()) return false;
    char me = player.get_symbol();
    char opp = (me == 'S') ? 'U' : 'S';
    return get_score(me) < get_score(opp);
}

bool SUS_Board::is_draw(const Player<char>& player) const {
    return is_full() && score_S == score_U;
}

std::unique_ptr<Board<char>> SUS_Board::clone() const {
    return std::make_unique<SUS_Board>(*this);
}

std::vector<Move<char>> SUS_Board::get_valid_moves(char symbol) const {
    std::vector<Move<char>> moves;
    for (int i = 0; i < rows; ++i)
        for (int j = 0; j < columns; ++j)
            if (board[i][j] == BLANK)
                moves.emplace_back(i, j, symbol);
    return moves;
}

SUS_AIPlayer::SUS_AIPlayer(std::string name, char symbol)
    : Player<char>(name, symbol, PlayerType::AI) {}

int SUS_AIPlayer::minimax(SUS_Board& b, char mover, char me, int alpha, int beta) {
    char opp = (me == 'S') ? 'U' : 'S';
    if (b.is_full())
        return b.get_score(me) - b.get_score(opp);

    char next = (mover == 'S') ? 'U' : 'S';
    bool maximizing = (mover == me);
    int best = maximizing ? std::numeric_limits<int>::min()
                          : std::numeric_limits<int>::max();

    for (const auto& m : b.get_valid_moves(mover)) {
        b.update_board(m);
        int val = minimax(b, next, me, alpha, beta);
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

std::optional<Move<char>> SUS_AIPlayer::choose_move() {
    const Board<char>* current = get_board_ptr();
    if (!current) return std::nullopt;

    std::unique_ptr<Board<char>> copy = current->clone();
    if (!copy) return std::nullopt;
    SUS_Board& b = static_cast<SUS_Board&>(*copy);

    char me = get_symbol();
    char opp = (me == 'S') ? 'U' : 'S';

    std::optional<Move<char>> best_move;
    int best_val = std::numeric_limits<int>::min();

    for (const auto& m : b.get_valid_moves(me)) {
        b.update_board(m);
        int val = minimax(b, opp, me,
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

SUS_UI::SUS_UI() : ConsoleUI<char>(3) {}

void SUS_UI::set_board(std::shared_ptr<SUS_Board> b) {
    board = b;
}

void SUS_UI::display_board_matrix(const std::vector<std::vector<char>>& matrix) const {
    ConsoleUI<char>::display_board_matrix(matrix);
    if (board) {
        std::cout << "Score -> S: " << board->get_score('S')
                  << " | U: " << board->get_score('U') << "\n\n";
    }
}

std::array<std::shared_ptr<Player<char>>, 2> SUS_UI::setup_players() {
    std::array<std::shared_ptr<Player<char>>, 2> players;
    const char symbols[2] = { 'S', 'U' };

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
            players[i] = std::make_shared<SUS_AIPlayer>(name, symbols[i]);
    }
    return players;
}

std::optional<Move<char>> SUS_UI::get_human_move(const Player<char>& player) {
    int x, y;
    std::cout << player.get_name() << " (" << player.get_symbol()
              << "), enter row and column (0-2): ";
    if (!(std::cin >> x >> y)) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        return std::nullopt;
    }
    return Move<char>(x, y, player.get_symbol());
}