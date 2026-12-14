#pragma once

#include "BoardGame_Framework.h"
#include <array>
#include <memory>
#include <optional>
#include <string>
#include <vector>

class SUS_Board : public bgf::Board<char> {
private:
    int score_S = 0;
    int score_U = 0;

    int& score_ref(char symbol);

    int count_sus_through(int x, int y) const;

public:
    static constexpr char BLANK = '.';

    SUS_Board();

    bool update_board(const bgf::Move<char>& move) override;
    bool is_win(const bgf::Player<char>& player) const override;
    bool is_lose(const bgf::Player<char>& player) const override;
    bool is_draw(const bgf::Player<char>& player) const override;

    bool undo_move(const bgf::Move<char>& move) override;
    std::unique_ptr<bgf::Board<char>> clone() const override;
    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;

    int get_score(char symbol) const;
    bool is_full() const;
};

class SUS_AIPlayer : public bgf::Player<char> {
private:
    int minimax(SUS_Board& b, char mover, char me, int alpha, int beta);

public:
    SUS_AIPlayer(std::string name, char symbol);
    std::optional<bgf::Move<char>> choose_move() override;
};

class SUS_UI : public bgf::ConsoleUI<char> {
private:
    std::shared_ptr<SUS_Board> board; // used only to print the scores

public:
    SUS_UI();

    void set_board(std::shared_ptr<SUS_Board> b);

    void display_board_matrix(const std::vector<std::vector<char>>& matrix) const override;
    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;
    std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;
};