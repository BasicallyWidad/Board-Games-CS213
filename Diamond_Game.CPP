#include "Diamond_Game.h"
#include <iostream>
#include <string>

using namespace std;
using namespace	bgf;
DiamondBoard::DiamondBoard() : Board<char>(7, 7,' ') {
	for (int i = 0; i < 7; i++)
		for (int j = 0; j < 7; j++)
			if (abs(i - 3) + abs(j - 3) > 3)
				board[i][j] = '#';
}
bool DiamondBoard::update_board(const Move<char>& move) {
	int x = move.get_x(), y = move.get_y();
	if (!in_bounds(x, y) || board[x][y] != ' ') return false;
	board[x][y] = move.get_symbol();
	n_moves++;
	return true;
}
bool DiamondBoard::undo_move(const Move<char>& move) {
	int x = move.get_x(), y = move.get_y();
	if (!in_bounds(x, y) || board[x][y] == ' ' || board[x][y] == '#') return false;
	board[x][y] = ' ';
	n_moves--;
	return true;
}
bool DiamondBoard::is_win(const Player<char>& player) const{
	char s = player.get_symbol();
	int count = 0;
	for (auto& row : board)
		for (char ch : row)
			if (ch == s) count++;
	if (count < 6) return false;
	int dr[4] = { 0,1,1,1 };
	int dc[4] = { 1,0,1,-1 };
	auto has_line = [&](int len, int d) {
		for (int r = 0; r < 7; r++)
			for (int c = 0; c < 7; c++){
				bool ok = true;
		for (int k = 0; k < len; k++) {
			int rr = r + k * dr[d], cc = c + k * dc[d];
			if (!in_bounds(rr, cc) || board[rr][cc] == '#') ok = false;
		}
		if (ok) return true;
		}
	return false;

};
bool three[4], four[4];
for (int d = 0; d < 4; d++) {
	three[d] = has_line(3, d);
	four[d] = has_line(4, d);
}
for (int a = 0; a < 4; a++)
	for (int b = 0; b < 4; b++)
		if (a != b && three[a] && four[b])
			return true;
return false;
}
bool DiamondBoard::is_draw(const Player<char>& player) const {
	return n_moves == PLAYED_CELLS && !is_win(player);
}
unique_ptr<Board<char>> DiamondBoard::clone() const {
	return make_unique<DiamondBoard>(*this);
}
vector <Move<char>> DiamondBoard::get_valid_moves(char symbol) const {
	vector<Move<char>> moves;
	for (int i = 0; i < 5; i++)
		for (int j = 0; j < 5; j++)
			if (board[i][j] == ' ')
				moves.emplace_back(i, j, symbol);
	return moves;
}
DiamondAI::DiamondAI(string name, char symbol) : Player<char>(name, symbol, PlayerType::AI) {}
int DiamondAI::evaluate(const Board<char>& b) const {
	char opp = (symbol == 'X') ? 'O' : 'X';
	auto& m = b.get_board_matrix();
	int dr[4] = { 0,1,1,1 };
	int dc[4] = { 1,0,1,-1 };
	int score = 0;
	for (int d = 0; d < 4; d++)
		for (int len = 3; len <= 4; len++)
			for (int r = 0; r < 5; r++)
				for (int c = 0; c < 5; c++) {
					int mine = 0, theirs = 0;
					bool inside = true;
					for (int k = 0; k < len; k++) {
						int rr = r + k * dr[d], cc = c + k * dc[d];
						if (!b.in_bounds(rr, cc) || m[rr][cc] == '#') { inside = false; break; }
						if (m[rr][cc] == symbol) mine++;
						else if (m[rr][cc] == opp) theirs++;
					}
					if (!inside) continue;
					if (theirs == 0) score += mine * mine * (len - 2);
					if (mine == 0) score -= theirs * theirs * (len - 2);
				}
	return score;
}
int DiamondAI::minimax(Board<char>& b, int depth, int alpha, int beta, bool maxi) {
	char opp = (symbol == 'X') ? 'O' : 'X';
	int n = b.get_n_moves();
	if (n >= 11) {
		Player<char> me("me", symbol, PlayerType::AI);
		Player<char> other("other", opp, PlayerType::HUMAN);
		if (b.is_win(me)) return 10000 + depth;
		if (b.is_win(other)) return -10000 - depth;
		if (n == 25) return 0;
	}
	if (depth == 0) return evaluate(b);
	int best = maxi ? -1000000 : 1000000;
	for (auto& move : b.get_valid_moves(maxi ? symbol : opp)) {
		b.update_board(move);
		int score = minimax(b, depth - 1, alpha, beta, !maxi);
		b.undo_move(move);
		if (maxi) { best = max(best, score); alpha = max(alpha, best); }
		else { best = min(best, score); beta = min(beta, best); }
		if (alpha >= beta) break;
	}
	return best;
}
optional<Move<char>> DiamondAI::choose_move() {
	if (!get_board_ptr()) return nullopt;
	auto sim = get_board_ptr()->clone();
	int bestScore = -1000000;
	optional<Move<char>> bestMove = nullopt;
	for (auto& move : sim->get_valid_moves(symbol)) {
		sim->update_board(move);
		int score = minimax(*sim, 2, -1000000, 1000000,	false);
		sim->undo_move(move);
		if (score > bestScore) {
			bestScore = score;
			bestMove = move;
		}
	}
	return bestMove;
}
void DiamondUI::display_board_matrix(const vector<vector<char>>& m) const {
	auto valid = [&](int r, int c) {
		return r >= 0 && r < 7 && c >= 0 && c < 7 && m[r][c] != '#';
		};
	cout << "\n   ";
	for (int c = 0; c < 7; c++) cout << "  " << c << " ";
	cout << "\n";
	for (int b = 0; b <= 7; b++) {
		// horizontal border line above row b
		string line = "   ";
		for (int c = 0; c <= 7; c++) {
			bool corner = valid(b - 1, c - 1) || valid(b - 1, c) || valid(b, c - 1) || valid(b, c);
			line += corner ? '+' : ' ';
			if (c < 7)
				line += (valid(b - 1, c) || valid(b, c)) ? "---" : "   ";
		}
		cout << line << "\n";
		if (b == 7) break;
		// row b with its cells
		line = " " + to_string(b) + " ";
		for (int c = 0; c <= 7; c++) {
			line += (valid(b, c - 1) || valid(b, c)) ? '|' : ' ';
			if (c < 7) {
				if (valid(b, c)) line += string(" ") + (m[b][c] == ' ' ? ' ' : m[b][c]) + " ";
				else line += "   ";
			}
		}
		cout << line << "\n";
	}
	cout << "\n";
}
array <shared_ptr<Player<char>>, 2> DiamondUI::setup_players() {
	auto create = [this](string label, char symbol) -> shared_ptr<Player<char>> {
		string name = prompt_player_name(label);
		PlayerType type = prompt_player_type(label);
		if (type == PlayerType::HUMAN)
			return make_shared<Player<char>>(name, symbol, PlayerType::HUMAN);
		if (type == PlayerType::RANDOM)
			return make_shared<RandomPlayer<char>>(name, symbol);
		return make_shared<DiamondAI>(name, symbol);
		};
	return { create("Player X", 'X'), create("Player O", 'O') };
}
optional <Move<char>>  DiamondUI::get_human_move(const Player<char>& player) {
	int x, y;
	cout << player.get_name() << " (" << player.get_symbol() << "), enter row and column (0-6): ";
	while (!(cin >> x >> y) || x < 0 || x > 6 || y < 0 || y > 6){
		cin.clear();
		cin.ignore(numeric_limits<streamsize>::max(), '\n');
		cout << "Invalid input. Enter row and column (0-6): ";
	}
	return Move<char>(x, y, player.get_symbol());
}
			