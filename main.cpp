#include "BoardGame_Framework.h"
#include "Infinity_XO.h"
#include "Numerical_XO.h"
#include "Memory_Game.h"
#include "SUS.h"
#include "Four_in_a_row.h"
#include "five_five.h"
#include "WordTicTacToe.h"
#include "Misere_Game.h"
#include "Diamond_Game.h"
#include "pyramid_XO.h"
#include "4x4_XO.h"
#include <iostream>

void play_infinity_xo()
{
    auto ui = std::make_shared<InfinityConsoleUI>();
    auto board = std::make_shared<InfinityBoard>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}

void play_numerical_xo()
{
    auto board = std::make_shared<NumericalTicTacToeBoard>();
    auto ui = std::make_shared<NumericalTicTacToeUI>();
    auto players = ui->setup_players();

    bgf::GameEngine<int> game(board, players, ui);
    game.run();
}

void play_memory_xo()
{
    auto board = std::make_shared<memory_game>();
    auto ui = std::make_shared<memory_console_ui>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}

void play_SUS()
{
    auto board = std::make_shared<SUS_Board>();
    auto ui = std::make_shared<SUS_UI>();
    ui->set_board(board);
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}

void play_Four_in_a_row()
{
    auto board = std::make_shared<FourInRow_Board>();
    auto ui = std::make_shared<FourInRow_UI>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}

void play_five_five()
{
    auto board = std::make_shared<FiveByFiveBoard>();
    auto ui = std::make_shared<FiveByFiveUI>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}

void play_WordTicTacToe()
{
    auto board = std::make_shared<WordBoard>("dic.txt");
    auto ui = std::make_shared<WordUI>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}

void play_misere_xo()
{
    auto board = std::make_shared<MisereBoard>();
    auto ui = std::make_shared<MisereConsoleUI>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}

void play_diamond_xo()
{
    auto board = std::make_shared<DiamondBoard>();
    auto ui = std::make_shared<DiamondUI>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}

void play_4x4_xo()
{
    auto board = std::make_shared<XO4x4Board>();
    auto ui = std::make_shared<XO4x4ConsoleUI>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}

void play_pyramid_xo()
{
    auto board = std::make_shared<pyramidBoard>();
    auto ui = std::make_shared<pyramidConsoleUI>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}

int main()
{
    while (true)
    {
        std::cout << "\n==============================\n"
                  << "   FCAI Board Games Menu\n"
                  << "==============================\n"
                  << "1. Infinity X-O (3x3)\n"
                  << "2. Numerical X-O (3x3)\n"
                  << "3. Memory X-O (3x3)\n"
                  << "4. SUS (3x3)\n"
                  << "5. Four in a Row (6x7)\n"
                  << "6. 5x5 X-O (5x5)\n"
                  << "7. Word X-O (3x3)\n"
                  << "8. Misere X-O (3x3)\n"
                  << "9. Diamond X-O (5x5)\n"
                  << "10. 4x4 X-O (4x4)\n"
                  << "11. Pyramid X-O (5x5)\n"
                  << "0. Exit\n"
                  << "Choose a game: ";

        int choice;
        if (!(std::cin >> choice))
        {
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            continue;
        }

        if (choice == 0)
            break;

        switch (choice)
        {
        case 1:
            play_infinity_xo();
            break;
        case 2:
            play_numerical_xo();
            break;
        case 3:
            play_memory_xo();
            break;
        case 4:
            play_SUS();
            break;
        case 5:
            play_Four_in_a_row();
            break;
        case 6:
            play_five_five();
            break;
        case 7:
            play_WordTicTacToe();
            break;
        case 8:
            play_misere_xo();
            break;
        case 9:
            play_diamond_xo();
            break;
        case 10:
            play_4x4_xo();
            break;
        case 11:
            play_pyramid_xo();
            break;
        default:
            std::cout << "Invalid choice. Try again.\n";
            break;
        }
    }
    return 0;
}
