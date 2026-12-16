#pragma once

#include "BoardGame_Framework.h"
#include <string>
#include <unordered_set>
#include <fstream>
#include <random>

class WordDictionary
{
private:
    std::unordered_set<std::string> words;

public:
    bool load_from_file(const std::string& filename);
    bool contains(const std::string& word) const;
};
class WordBoard : public bgf::Board<char>
{
private:
    WordDictionary dictionary;
    bool dictionary_loaded;
    bool has_valid_word() const;
public:
    WordBoard(const std::string& dictionary_file);
    bool update_board(const bgf::Move<char>& move) override;
    bool is_win(const bgf::Player<char>& player) const override;
    bool is_draw(const bgf::Player<char>& player) const override;
    std::vector<bgf::Move<char>> get_valid_moves(char letter) const override;
    bool undo_move(const bgf::Move<char>& move) override;
    std::unique_ptr<bgf::Board<char>> clone() const override;
};

class WordAIPlayer : public bgf::Player<char>
{
private:
    std::mt19937 rng{ std::random_device{}() };

public:
    WordAIPlayer(const std::string& name);

    std::optional<bgf::Move<char>> choose_move() override;
};
class WordRandomPlayer : public bgf::Player<char>
{
private:
    std::mt19937 rng{ std::random_device{}() };
public:
    WordRandomPlayer(const std::string& name);
    std::optional<bgf::Move<char>> choose_move() override;
};
class WordUI : public bgf::ConsoleUI<char>
{
public:
    WordUI();
    std::array<std::shared_ptr<bgf::Player<char>>, 2>
        setup_players() override;
    std::optional<bgf::Move<char>>
        get_human_move(const bgf::Player<char>& player) override;
};

