#include "Memory_Game.h"
#include <algorithm>

memory_game::memory_game() : Board<char>(3, 3, ' ') {
}
bool memory_game::update_board(const Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();
    if (!in_bounds(x, y)) {
        return false;
    }
    if (board[x][y] != ' ') {
        return false;
    }
    board[x][y] = move.get_symbol();
    n_moves++;
    return true;
}

bool memory_game::undo_move(const Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();
    if (!in_bounds(x, y) || board[x][y] == ' ') {
        return false;
    }
    board[x][y] = ' ';
    n_moves--;
    return true;
}

bool memory_game::is_win(const Player<char>& player) const {
    char symbol = player.get_symbol();
    for (int i = 0; i < 3; ++i) {
        if (board[i][0] == symbol && board[i][1] == symbol && board[i][2] == symbol) {
            return true;
        }
    }
    for (int j = 0; j < 3; ++j) {
        if (board[0][j] == symbol && board[1][j] == symbol && board[2][j] == symbol) {
            return true;
        }
    }
    if (board[0][0] == symbol && board[1][1] == symbol && board[2][2] == symbol) {
        return true;
    }
    if (board[0][2] == symbol && board[1][1] == symbol && board[2][0] == symbol) {
        return true;
    }
    return false;
}

bool memory_game::is_draw(const Player<char>& player) const {
    return n_moves == 9 && !is_win(player);
}

vector<vector<char>> memory_game::get_display_matrix() const {
    vector<vector<char>> display(3, vector<char>(3, ' '));
    for (int i = 0; i < 3; ++i) {
        for (int j = 0; j < 3; ++j) {
            if (board[i][j] != ' ') {
                display[i][j] = '/';
            }
        }
    }
    return display;
}

unique_ptr<Board<char>> memory_game::clone() const {
    return make_unique<memory_game>(*this);
}

vector<Move<char>> memory_game::get_valid_moves(char symbol) const {
    vector<Move<char>> moves;
    for (int i = 0; i < 3; ++i) {
        for (int j = 0; j < 3; ++j) {
            if (board[i][j] == ' ') {
                moves.emplace_back(i, j, symbol);
            }
        }
    }
    return moves;
}

// ==================== memory_player ====================

memory_player::memory_player(std::string name, char symbol)
    : Player<char>(name, symbol, PlayerType::HUMAN) {
}

memory_minimax_player::memory_minimax_player(std::string name, char symbol)
    : Player<char>(name, symbol, PlayerType::AI) {
}

char memory_minimax_player::opponent_symbol() const {
    return (this->symbol == 'X') ? 'O' : 'X';
}

int memory_minimax_player::minimax(Board<char>& sim_board, int depth, bool is_maximizing) const {
    Player<char> self_probe(this->name, this->symbol, PlayerType::AI);
    Player<char> opp_probe("Opponent", opponent_symbol(), PlayerType::HUMAN);

    if (sim_board.is_win(self_probe)) return 10 - depth;
    if (sim_board.is_win(opp_probe)) return depth - 10;
    if (sim_board.is_draw(self_probe)) return 0;

    if (is_maximizing) {
        int best_score = numeric_limits<int>::min();
        for (const auto& move : sim_board.get_valid_moves(this->symbol)) {
            sim_board.update_board(move);
            best_score = max(best_score, minimax(sim_board, depth + 1, false));
            sim_board.undo_move(move);
        }
        return best_score;
    }
    else {
        int best_score = numeric_limits<int>::max();
        for (const auto& move : sim_board.get_valid_moves(opponent_symbol())) {
            sim_board.update_board(move);
            best_score = min(best_score, minimax(sim_board, depth + 1, true));
            sim_board.undo_move(move);
        }
        return best_score;
    }
}

optional<Move<char>> memory_minimax_player::choose_move() {
    const Board<char>* board = this->get_board_ptr();
    if (!board) return nullopt;

    unique_ptr<Board<char>> sim_board = board->clone();
    if (!sim_board) return nullopt;

    vector<Move<char>> candidates = sim_board->get_valid_moves(this->symbol);
    if (candidates.empty()) return nullopt;

    int best_score = numeric_limits<int>::min();
    optional<Move<char>> best_move = nullopt;

    for (const auto& move : candidates) {
        sim_board->update_board(move);
        int score = minimax(*sim_board, 0, false);
        sim_board->undo_move(move);

        if (score > best_score) {
            best_score = score;
            best_move = move;
        }
    }
    return best_move;
}

memory_console_ui::memory_console_ui() : ConsoleUI<char>(3) {
}

array<shared_ptr<Player<char>>, 2> memory_console_ui::setup_players() {
    auto create_player = [this](const string& label, char symbol) -> shared_ptr<Player<char>> {
        string name = prompt_player_name(label);
        PlayerType type = prompt_player_type(label);

        switch (type) {
        case PlayerType::RANDOM:
            return make_shared<RandomPlayer<char>>(name, symbol);
        case PlayerType::AI:
            return make_shared<memory_minimax_player>(name, symbol);
        case PlayerType::HUMAN:
        default:
            return make_shared<memory_player>(name, symbol);
        }
    };

    return {
        create_player("Player X", 'X'),
        create_player("Player O", 'O')
    };
}

optional<Move<char>> memory_console_ui::get_human_move(const Player<char>& player) {
    int x, y;

    cout << player.get_name()
        << " (" << player.get_symbol() << ") ";

    cout << "Enter row and column (0-2): ";

    if (!(cin >> x >> y)) {
        cin.clear();
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
        cout << "Invalid input. Please enter two integers.\n";
        return nullopt;
    }
    return Move<char>(x, y, player.get_symbol());
}
