#include "Numerical_XO.h"
#include <iomanip>
#include <iostream>
#include <limits>

using namespace std;

NumericalTicTacToeBoard::NumericalTicTacToeBoard()
    : bgf::Board<int>(3, 3, 0) {
}

bool NumericalTicTacToeBoard::update_board(const bgf::Move<int>& move) {
    int x = move.get_x();
    int y = move.get_y();
    int number = move.get_symbol();
    if (!in_bounds(x, y))
        return false;
    if (board[x][y] != 0)
        return false;
    if (number < 1 || number > 9)
        return false;
    if (used[number])
        return false;

    bool expected_odd = (n_moves % 2 == 0);
    if ((number % 2 == 1) != expected_odd)
        return false;
    board[x][y] = number;
    used[number] = true;
    last_x = x;
    last_y = y;
    last_number = number;
    n_moves++;
    return true;
}

bool NumericalTicTacToeBoard::is_win(const bgf::Player<int>& player) const {
    if (last_number == 0)
        return false;

    bool player_is_odd = (player.get_symbol() == 1);

    if ((last_number % 2 == 1) != player_is_odd)
        return false;

    const int lines[8][3][2] = {
        {{0,0}, {0,1}, {0,2}},
        {{1,0}, {1,1}, {1,2}},
        {{2,0}, {2,1}, {2,2}},
        {{0,0}, {1,0}, {2,0}},
        {{0,1}, {1,1}, {2,1}},
        {{0,2}, {1,2}, {2,2}},
        {{0,0}, {1,1}, {2,2}},
        {{0,2}, {1,1}, {2,0}}
    };

    for (int i = 0; i < 8; i++) {
        int sum = 0;
        bool contains_last_move = false;
        bool complete = true;

        for (int j = 0; j < 3; j++) {
            int x = lines[i][j][0];
            int y = lines[i][j][1];

            if (board[x][y] == 0)
                complete = false;

            sum += board[x][y];

            if (x == last_x && y == last_y)
                contains_last_move = true;
        }

        if (sum == 15 && contains_last_move && complete)
            return true;
    }

    return false;
}

bool NumericalTicTacToeBoard::is_draw(const bgf::Player<int>& player) const {
    return n_moves == 9;
}

vector<bgf::Move<int>> NumericalTicTacToeBoard::get_valid_moves(int symbol) const {
    vector<bgf::Move<int>> moves;
    bool odd = (symbol == 1);
    for (int i = 0; i < 3; i++) {
        for (int j = 0; j < 3; j++) {
            if (board[i][j] != 0)
                continue;
            for (int number = 1; number <= 9; number++) {
                if (used[number])
                    continue;
                if ((number % 2 == 1) != odd)
                    continue;
                moves.emplace_back(i, j, number);
            }
        }
    }
    return moves;
}

NumericalTicTacToeUI::NumericalTicTacToeUI()
    : bgf::ConsoleUI<int>(3) {
}

void NumericalTicTacToeUI::display_board_matrix(
    const vector<vector<int>>& matrix
) const {
    cout << "\n       0   1   2\n";
    cout << "     -------------\n";
    for (int i = 0; i < 3; i++) {
        cout << "  " << i << "  |";
        for (int j = 0; j < 3; j++) {
            if (matrix[i][j] == 0)
                cout << "   |";
            else
                cout << setw(3) << matrix[i][j] << "|";
        }
        cout << "\n     -------------\n";
    }
    cout << endl;
}

array<shared_ptr<bgf::Player<int>>, 2>
NumericalTicTacToeUI::setup_players() {
    array<shared_ptr<bgf::Player<int>>, 2> players;
    for (int i = 0; i < 2; i++) {
        string name = prompt_player_name(
            "Player " + to_string(i + 1)
        );
        int choice;
        cout << "\nChoose player type:\n";
        cout << "1. Human\n";
        cout << "2. Random Computer\n";
        cout << "> ";
        while (!(cin >> choice) ||
               choice < 1 || choice > 2) {

            cin.clear();

            cin.ignore(
                numeric_limits<streamsize>::max(),
                '\n'
            );
            cout << "Invalid choice. Enter 1 or 2: ";
        }
        if (choice == 1) {
            players[i] = make_shared<bgf::Player<int>>(
                name,
                i + 1,
                bgf::PlayerType::HUMAN
            );

        }
        else {

            players[i] = make_shared<bgf::RandomPlayer<int>>(
                name,
                i + 1
            );
        }
    }
    return players;
}

optional<bgf::Move<int>>
NumericalTicTacToeUI::get_human_move(const bgf::Player<int>& player) {
    int row, col, number;
    cout << "\n" << player.get_name() << "'s turn.\n";
    if (player.get_symbol() == 1)
        cout << "Choose an ODD number (1,3,5,7,9)\n";
    else
        cout << "Choose an EVEN number (2,4,6,8)\n";
    cout << "Enter row, column and number: ";
    if (!(cin >> row >> col >> number)) {
        cin.clear();
        cin.ignore(
            numeric_limits<streamsize>::max(),
            '\n'
        );
        return nullopt;
    }
    return bgf::Move<int>(row, col, number);
}