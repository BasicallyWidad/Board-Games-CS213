#pragma once
#include <string>
#include <optional>
#include <array>
#include <memory>
#include <vector>
#include "BoardGame_Framework.h"
#include <utility>
class FiveByFiveBoard : public bgf::Board<char>
{
public:
    FiveByFiveBoard();
    // Mandatory overrides
    bool update_board(const bgf::Move<char> &move) override;
    bool is_win(const bgf::Player<char> &player) const override;
    bool is_lose(const bgf::Player<char> &player) const override;
    bool is_draw(const bgf::Player<char> &player) const override;
    // Smart AI support
    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;
    bool undo_move(const bgf::Move<char> &move) override;
    std::unique_ptr<bgf::Board<char>> clone() const override;
};
class FiveByFiveAIPlayer : public bgf::Player<char>
{
public:
    FiveByFiveAIPlayer(std::string name, char symbol);
    std::optional<bgf::Move<char>> choose_move() override;
};
class FiveByFiveUI : public bgf::ConsoleUI<char>
{
public:
    FiveByFiveUI();

    std::array<std::shared_ptr<bgf::Player<char>>, 2>
    setup_players() override;

    std::optional<bgf::Move<char>>
    get_human_move(const bgf::Player<char> &player) override;
};