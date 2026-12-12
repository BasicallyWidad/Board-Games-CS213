#pragma once

#include "BoardGame_Framework.h"
#include <array>
#include <memory>
#include <optional>
#include <string>
#include <vector>
#include <unordered_map>
using namespace std;
using namespace bgf;
class DiamondBoard : public Board<char> {
private:
	static constexpr int PLAYED_CELLS = 25;
	bool has_segment(char s, int r, int c, int dr, int dc, int len)const;
	bool has_line_in_direction(char s, int d, int len)const;
public:
	DiamondBoard();
	bool update_board(const Move<char>& move) override;
	bool undo_move(const Move<char>& move) override;
	bool is_win(const Player<char>& player) const override;
	bool is_draw(const Player<char>& player) const override;
	unique_ptr <Board<char>> clone() const override;
	vector <Move<char>> get_valid_moves(char symbol) const override;
};
class DiamondAI : public Player<char> {
	int evaluate(const Board<char>& b) const;
	int minimax(Board<char>& b,int depth, int alpha, int beta, bool maxi);
public:
	DiamondAI(string name, char symbol);
	optional<Move<char>> choose_move() override;
};
class DiamondUI : public ConsoleUI<char> {
public:
	DiamondUI() : ConsoleUI <char>(3) {};
	void display_board_matrix(const vector<vector<char>>& m) const override;
	array<shared_ptr<Player<char>>, 2> setup_players() override;
	optional <Move<char>> get_human_move(const Player<char>& player) override;
};