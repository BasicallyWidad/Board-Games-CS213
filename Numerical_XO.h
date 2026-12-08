#pragma once

#include "BoardGame_Framework.h"
#include <array>
#include <memory>
#include <optional>
#include <string>
#include <vector>

class NumericalTicTacToeBoard : public bgf::Board<int> {
private:
    std::array<bool, 10> used{};
    int last_x = -1;
    int last_y = -1;
    int last_number = 0;

public:
    NumericalTicTacToeBoard();

    bool update_board(const bgf::Move<int>& move) override;
    bool is_win(const bgf::Player<int>& player) const override;
    bool is_draw(const bgf::Player<int>& player) const override;
    std::vector<bgf::Move<int>> get_valid_moves(int symbol) const override;
};

class NumericalTicTacToeUI : public bgf::ConsoleUI<int> {
public:
    NumericalTicTacToeUI();

    void display_board_matrix(
        const std::vector<std::vector<int>>& matrix
    ) const override;

    std::array<std::shared_ptr<bgf::Player<int>>, 2>
    setup_players() override;

    std::optional<bgf::Move<int>>
    get_human_move(const bgf::Player<int>& player) override;
};