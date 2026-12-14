#pragma once

#include "BoardGame_Framework.h"

#include <array>
#include <memory>
#include <optional>
#include <string>
#include <vector>

class FourInRow_Board : public bgf::Board<char> {
public:
    static constexpr char BLANK = '.';
    static constexpr int ROWS = 6;
    static constexpr int COLS = 7;

    FourInRow_Board();

    bool update_board(const bgf::Move<char>& move) override;
    bool is_win(const bgf::Player<char>& player) const override;
    bool is_draw(const bgf::Player<char>& player) const override;

    bool undo_move(const bgf::Move<char>& move) override;
    std::unique_ptr<bgf::Board<char>> clone() const override;
    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;

    bool has_four(char symbol) const;
    bool is_full() const;
    // Lowest empty row in a column, or -1 if the column is full / invalid
    int lowest_empty_row(int col) const;
};

class FourInRow_AIPlayer : public bgf::Player<char> {
private:
    int depth_limit;

    int evaluate(const FourInRow_Board& b, char me) const;
    int minimax(FourInRow_Board& b, int depth, char mover, char me, int alpha, int beta);

public:
    FourInRow_AIPlayer(std::string name, char symbol, int depth = 5);
    std::optional<bgf::Move<char>> choose_move() override;
};

class FourInRow_UI : public bgf::ConsoleUI<char> {
public:
    FourInRow_UI();

    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;
    std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;
};