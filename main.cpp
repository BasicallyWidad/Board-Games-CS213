#if 0
#include "BoardGame_Framework.h"
#include "Infinity_XO.h"
#include "Numerical_XO.h"
#include "4x4_XO.h"
#include "Diamond_Game.h"
#include "Memory_Game.h"
#include "Misere_Game.h"
#include "pyramid_XO.h"
#include <iostream>

void play_infinity_xo() {
    auto ui = std::make_shared<InfinityConsoleUI>();
    auto board = std::make_shared<InfinityBoard>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}

void play_numerical_xo() {
    auto board = std::make_shared<NumericalTicTacToeBoard>();
    auto ui = std::make_shared<NumericalTicTacToeUI>();
    auto players = ui->setup_players();

    bgf::GameEngine<int> game(board, players, ui);
    game.run();
}


void play_4x4_xo() {
    auto ui = std::make_shared<XO4x4ConsoleUI>();
    auto board = std::make_shared<XO4x4Board>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}

void play_diamond() {
    auto ui = std::make_shared<DiamondUI>();
    auto board = std::make_shared<DiamondBoard>();
    auto players = ui->setup_players();
}

void play_memory_game() {
    auto ui = std::make_shared<memory_console_ui>();
    auto board = std::make_shared<memory_game>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}
void play_misere_game() {
    auto ui = std::make_shared<MisereConsoleUI>();
    auto board = std::make_shared<MisereBoard>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}

void play_pyramid_xo() {
    auto ui = std::make_shared<pyramidConsoleUI>();
    auto board = std::make_shared<pyramidBoard>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}

int main() {
    while (true) {
        std::cout << "\n==============================\n"
            << "   FCAI Board Games Menu\n"
            << "==============================\n"
            << "1. Infinity X-O (3x3)\n"
            << "2. Numerical X-O (3x3)\n"
            << "3. X-O (4x4)\n"
            << "4. Diamond Game\n"
            << "5. Memory Game\n"
            << "6. Misere Game\n"
            << "7. Pyramid X-O \n"
            << "0. Exit\n"
            << "Choose a game: ";

        int choice;
        if (!(std::cin >> choice)) {
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            continue;
        }

        if (choice == 0) break;

        switch (choice) {
        case 1:
            play_infinity_xo();
            break;
        case 2:
            play_numerical_xo();
            break;
        case 3:
            play_4x4_xo();
            break;
        case 4:
            play_pyramid_xo();
            break;
        default:
            std::cout << "Invalid choice. Try again.\n";
            break;
        }
    }
    return 0;
}

#endif