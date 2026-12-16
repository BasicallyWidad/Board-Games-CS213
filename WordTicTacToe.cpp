#include "WordTicTacToe.h"
#include <cctype>
#include <cstdlib>
#include <iostream>
#include <limits>
using namespace std;

bool WordDictionary::load_from_file(const std::string& filename)
{
    std::ifstream file(filename);
    if (!file.is_open())
        return false;
    std::string word;
    while (std::getline(file, word))
    {
        // dic.txt uses Windows line endings, so strip the trailing '\r'
        if (!word.empty() && word.back() == '\r')
            word.pop_back();
        if (!word.empty())
            words.insert(word);
    }
    return !words.empty();
}
bool WordDictionary::contains(const std::string& word) const
{
    return words.find(word) != words.end();
}
WordBoard::WordBoard(const std::string& dictionary_file)
    : bgf::Board<char>(3, 3, ' ')
{
    dictionary_loaded = dictionary.load_from_file(dictionary_file);
    if (!dictionary_loaded)
        std::cerr << "ERROR: cannot load dictionary: " << dictionary_file << "\n";
}
bool WordBoard::update_board(const bgf::Move<char>& move)
{
    int x = move.get_x();
    int y = move.get_y();
    if (!dictionary_loaded)
        return false;
    if (!in_bounds(x, y))
        return false;

    if (board[x][y] != ' ')
        return false;
    char letter = toupper(move.get_symbol());
    if (letter < 'A' || letter > 'Z')
        return false;
    board[x][y] = letter;
    n_moves++;
    return true;
}
bool WordBoard::has_valid_word() const
{
    string words[8];
    // Rows
    for (int i = 0; i < 3; i++)
    {
        words[i] = "";
        for (int j = 0; j < 3; j++)
            words[i] += board[i][j];
    }
    // Columns
    for (int j = 0; j < 3; j++)
    {
        words[3 + j] = "";
        for (int i = 0; i < 3; i++)
            words[3 + j] += board[i][j];
    }
    // Diagonals
    words[6] = string() + board[0][0] + board[1][1] + board[2][2];
    words[7] = string() + board[0][2] + board[1][1] + board[2][0];
    for (const string& word : words)
    {
        if (dictionary.contains(word))
            return true;
    }
    return false;
}
bool WordBoard::is_win(const bgf::Player<char>& player) const
{
    return has_valid_word();
}
bool WordBoard::is_draw(const bgf::Player<char>& player) const
{
    return n_moves == 9 && !has_valid_word();
}
std::vector<bgf::Move<char>> WordBoard::get_valid_moves(char letter) const
{
    std::vector<bgf::Move<char>> moves;
    letter = toupper(letter);
    for (int i = 0; i < 3; i++)
    {
        for (int j = 0; j < 3; j++)
        {
            if (board[i][j] == ' ')
                moves.push_back(bgf::Move<char>(i, j, letter));
        }
    }
    return moves;
}
bool WordBoard::undo_move(const bgf::Move<char>& move)
{
    int x = move.get_x();
    int y = move.get_y();
    if (!in_bounds(x, y))
        return false;
    if (board[x][y] != toupper(move.get_symbol()))
        return false;
    board[x][y] = ' ';
    n_moves--;
    return true;
}
std::unique_ptr<bgf::Board<char>> WordBoard::clone() const
{
    return std::make_unique<WordBoard>(*this);
}
WordAIPlayer::WordAIPlayer(const std::string& name)
    : bgf::Player<char>(name, ' ', bgf::PlayerType::AI)
{
}
std::optional<bgf::Move<char>> WordAIPlayer::choose_move()
{
    const bgf::Board<char>* base = this->get_board_ptr();
    const WordBoard* word_board =
        dynamic_cast<const WordBoard*>(base);
    if (word_board == nullptr)
        return std::nullopt;
    std::vector<bgf::Move<char>> all_moves;
    // Try every letter in every empty cell
    for (char letter = 'A'; letter <= 'Z'; letter++)
    {
        auto moves = word_board->get_valid_moves(letter);
        for (const auto& move : moves)
        {
            // Save all possible moves
            all_moves.push_back(move);
            // Create a copy and test this move
            auto test_board = word_board->clone();

            if (test_board->update_board(move) &&
                test_board->is_win(*this))
            {
                return move;
            }
        }
    }
    // No immediate winning move
    if (all_moves.empty())
        return std::nullopt;
    std::uniform_int_distribution<int> dist(
        0, static_cast<int>(all_moves.size()) - 1
    );
    return all_moves[dist(rng)];
}
WordRandomPlayer::WordRandomPlayer(const std::string& name)
    : bgf::Player<char>(name, ' ', bgf::PlayerType::RANDOM)
{
}
std::optional<bgf::Move<char>> WordRandomPlayer::choose_move()
{
    const bgf::Board<char>* base = this->get_board_ptr();
    const WordBoard* word_board =
        dynamic_cast<const WordBoard*>(base);
    if (word_board == nullptr)
        return std::nullopt;
    std::vector<bgf::Move<char>> all_moves;
    // Generate every possible letter and position
    for (char letter = 'A'; letter <= 'Z'; letter++)
    {
        auto moves = word_board->get_valid_moves(letter);
        for (const auto& move : moves)
            all_moves.push_back(move);
    }
    if (all_moves.empty())
        return std::nullopt;
    // Choose a random move
    std::uniform_int_distribution<int> dist(
        0, static_cast<int>(all_moves.size()) - 1
    );
    return all_moves[dist(rng)];
}
WordUI::WordUI()
    : bgf::ConsoleUI<char>(3)
{
}
std::array<std::shared_ptr<bgf::Player<char>>, 2>
WordUI::setup_players()
{
    std::array<std::shared_ptr<bgf::Player<char>>, 2> players;
    for (int i = 0; i < 2; i++)
    {
        std::string label = "Player " + std::to_string(i + 1);
        std::string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label);
        if (type == bgf::PlayerType::HUMAN)
        {
            players[i] = std::make_shared<bgf::Player<char>>(
                name, ' ', bgf::PlayerType::HUMAN
            );
        }
        else if (type == bgf::PlayerType::RANDOM)
        {
            players[i] = std::make_shared<WordRandomPlayer>(name);
        }
        else
        {
            players[i] = std::make_shared<WordAIPlayer>(name);
        }
    }
    return players;
}
// Ask until the user enters 0, 1 or 2
static int read_index(const std::string& prompt)
{
    int value;
    while (true)
    {
        std::cout << prompt;
        if (std::cin >> value && value >= 0 && value <= 2)
            return value;
        if (std::cin.eof())
            std::exit(0);
        std::cout << "Invalid value, enter 0, 1 or 2.\n";
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
    }
}
// Ask until the user enters a letter
static char read_letter()
{
    char letter;
    while (true)
    {
        std::cout << "Enter letter (A-Z): ";
        if (!(std::cin >> letter))
            std::exit(0);
        if (std::isalpha(static_cast<unsigned char>(letter)))
            return static_cast<char>(std::toupper(static_cast<unsigned char>(letter)));
        std::cout << "Invalid letter.\n";
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
    }
}
std::optional<bgf::Move<char>>
WordUI::get_human_move(const bgf::Player<char>& player)
{
    std::cout << player.get_name() << "'s turn\n";
    int x = read_index("Enter row (0-2): ");
    int y = read_index("Enter column (0-2): ");
    char letter = read_letter();
    return bgf::Move<char>(x, y, letter);
}
