
#include "framework.h"
#include <iostream>
#include <memory>
#include <array>
#include <vector>
#include <string>
#include <iomanip>
#include <limits>
#include <optional>
using namespace std;

class NumericalTicTacToeBoard : public bgf::Board<int> {
private:
    array<bool, 10> used{};
    int last_x = -1;
    int last_y = -1;
    int last_number = 0;
public:
    NumericalTicTacToeBoard()
        : bgf::Board<int>(3, 3, 0) {
    }
    bool update_board(const bgf::Move<int>& move) override {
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

bool is_win(const bgf::Player<int>& player) const override {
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

    bool is_draw(const bgf::Player<int>& player) const override {
        return n_moves == 9;
    }
    vector<bgf::Move<int>> get_valid_moves(int symbol) const override {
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
};

class NumericalTicTacToeUI : public bgf::ConsoleUI<int> {
public:
    NumericalTicTacToeUI()
        : bgf::ConsoleUI<int>(3) {
    }
    void display_board_matrix(
        const vector<vector<int>>& matrix
    ) const override {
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
    setup_players() override {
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
    get_human_move(const bgf::Player<int>& player) override {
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
};
int main() {
    auto board = make_shared<NumericalTicTacToeBoard>();
    auto ui = make_shared<NumericalTicTacToeUI>();
    auto players = ui->setup_players();
    bgf::GameEngine<int> game(
        board,
        players,
        ui
    );
    game.run();
    return 0;
}
