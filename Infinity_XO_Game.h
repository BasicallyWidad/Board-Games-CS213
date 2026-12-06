#pragma once
 
#include "BoardGame_Framework.h"
#include <array>
#include <memory>
#include <optional>
#include <string>
#include <vector>
#include <deque>


class XOBoard : public bgf::Board<char> {
private:
    static constexpr char BLANK = ' ';

public:
    XOBoard();

    bool update_board(const bgf::Move<char>& move) override;
    bool undo_move(const bgf::Move<char>& move) override;
    bool is_win(const bgf::Player<char>& player) const override;
    bool is_draw(const bgf::Player<char>& player) const override;

    std::unique_ptr<bgf::Board<char>> clone() const override;
    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;

    static constexpr int MAX_MARKS_PER_PLAYER = 3;
    std::deque<bgf::Move<char>> x_marks;
    std::deque<bgf::Move<char>> o_marks;
};

class XOConsoleUI : public bgf::ConsoleUI<char> {
public:
    XOConsoleUI();

    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;
    std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;
};