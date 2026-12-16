#include <iostream>
#include <limits>
#include "five_five.h"
using namespace std;

FiveByFiveBoard::FiveByFiveBoard() : bgf::Board<char>(5, 5, ' ') {}
bool FiveByFiveBoard::update_board(const bgf::Move<char> &move)
{
    int x = move.get_x();
    int y = move.get_y();
    char symbol = move.get_symbol();

    if (!in_bounds(x, y))
        return false;

    if (get_cell(x, y) != ' ')
        return false;

    if (symbol != 'X' && symbol != 'O')
        return false;

    if (n_moves >= 24)
        return false;

    board[x][y] = symbol;
    n_moves++;
    return true;
}
static pair<int, int> count_sequences(const FiveByFiveBoard &board, char symbol)
{
    char opponent = (symbol == 'X') ? 'O' : 'X';
    int player_count = 0, opponent_count = 0;
    const int dx[] = {0, 1, 1, 1};
    const int dy[] = {1, 0, 1, -1};
    for (int i = 0; i < 5; i++)
    {
        for (int j = 0; j < 5; j++)
        {
            for (int d = 0; d < 4; d++)
            {
                int x = i + 2 * dx[d];
                int y = j + 2 * dy[d];
                if (!board.in_bounds(x, y))
                    continue;
                char first = board.get_cell(i, j);
                char second = board.get_cell(i + dx[d], j + dy[d]);
                char third = board.get_cell(x, y);
                if (first == second && second == third)
                {
                    if (first == symbol)
                        player_count++;
                    else if (first == opponent)
                        opponent_count++;
                }
            }
        }
    }
    return {player_count, opponent_count};
}
bool FiveByFiveBoard::is_win(const bgf::Player<char> &player) const
{
    if (n_moves < 24)
        return false;
    auto [mine, opponent] = count_sequences(*this, player.get_symbol());
    return mine > opponent;
}
bool FiveByFiveBoard::is_lose(const bgf::Player<char> &player) const
{
    if (n_moves < 24)
        return false;
    auto [mine, opponent] = count_sequences(*this, player.get_symbol());
    return mine < opponent;
}
bool FiveByFiveBoard::is_draw(const bgf::Player<char> &player) const
{
    if (n_moves < 24)
        return false;
    auto [mine, opponent] = count_sequences(*this, player.get_symbol());
    return mine == opponent;
}
vector<bgf::Move<char>> FiveByFiveBoard::get_valid_moves(char symbol) const
{
    vector<bgf::Move<char>> moves;
    if (n_moves >= 24)
        return moves;

    if (symbol != 'X' && symbol != 'O')
        return moves;

    for (int i = 0; i < 5; i++)
    {
        for (int j = 0; j < 5; j++)
        {
            if (board[i][j] == ' ')
            {
                moves.push_back(bgf::Move<char>(i, j, symbol));
            }
        }
    }
    return moves;
}
bool FiveByFiveBoard::undo_move(const bgf::Move<char> &move)
{
    int x = move.get_x();
    int y = move.get_y();
    char symbol = move.get_symbol();
    if (!in_bounds(x, y))
        return false;
    if (get_cell(x, y) != symbol)
        return false;
    if (n_moves <= 0)
        return false;
    board[x][y] = ' ';
    n_moves--;
    return true;
}
unique_ptr<bgf::Board<char>> FiveByFiveBoard::clone() const
{
    return make_unique<FiveByFiveBoard>(*this);
}
FiveByFiveAIPlayer::FiveByFiveAIPlayer(string name, char symbol)
    : bgf::Player<char>(name, symbol, bgf::PlayerType::AI)
{
}
std::optional<bgf::Move<char>> FiveByFiveAIPlayer::choose_move()
{
    const auto *b = get_board_ptr();
    if (!b)
        return std::nullopt;
    char s = get_symbol();
    char opp = (s == 'X') ? 'O' : 'X';
    auto moves = b->get_valid_moves(s);
    if (moves.empty())
        return std::nullopt;
    const int dx[] = {0, 1, 1, 1};
    const int dy[] = {1, 0, 1, -1};
    int bestScore = -1;
    std::optional<bgf::Move<char>> bestMove;
    for (const auto &m : moves)
    {
        int x = m.get_x(), y = m.get_y(), score = 0;
        for (int d = 0; d < 4; d++)
        {
            for (int k = -2; k <= 0; k++)
            {
                int r = x + k * dx[d];
                int c = y + k * dy[d];
                int endR = r + 2 * dx[d];
                int endC = c + 2 * dy[d];
                if (!b->in_bounds(r, c) || !b->in_bounds(endR, endC))
                    continue;
                int mine = 0, enemy = 0;
                for (int t = 0; t < 3; t++)
                {
                    int nr = r + t * dx[d], nc = c + t * dy[d];
                    if (nr == x && nc == y)
                        continue;
                    char cell = b->get_cell(nr, nc);
                    if (cell == s)
                        mine++;
                    else if (cell == opp)
                        enemy++;
                }
                if (enemy == 0)
                    score += (mine == 2) ? 10 : (mine == 1) ? 3
                                                            : 1;
                else if (mine == 0)
                    score += (enemy == 2) ? 8 : 2;
            }
        }
        if (score > bestScore)
        {
            bestScore = score;
            bestMove = m;
        }
    }
    return bestMove;
}
FiveByFiveUI::FiveByFiveUI()
    : bgf::ConsoleUI<char>(3)
{
}
std::array<std::shared_ptr<bgf::Player<char>>, 2>
FiveByFiveUI::setup_players()
{
    std::array<std::shared_ptr<bgf::Player<char>>, 2> players;
    for (int i = 0; i < 2; i++)
    {
        char symbol = (i == 0) ? 'X' : 'O';
        std::string label = "Player " + std::to_string(i + 1);
        std::string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label);
        if (type == bgf::PlayerType::HUMAN)
        {
            players[i] = std::make_shared<bgf::Player<char>>(
                name, symbol, type);
        }
        else if (type == bgf::PlayerType::RANDOM)
        {
            players[i] = std::make_shared<bgf::RandomPlayer<char>>(
                name, symbol);
        }
        else
        {
            players[i] = std::make_shared<FiveByFiveAIPlayer>(
                name, symbol);
        }
    }
    return players;
}
std::optional<bgf::Move<char>>
FiveByFiveUI::get_human_move(const bgf::Player<char> &player)
{
    int row, column;
    std::cout << player.get_name()
              << " (" << player.get_symbol()
              << "), enter row and column: ";
    if (!(std::cin >> row >> column))
    {
        std::cin.clear();
        std::cin.ignore(
            std::numeric_limits<std::streamsize>::max(), '\n');
        return std::nullopt;
    }
    return bgf::Move<char>(row, column, player.get_symbol());
}
