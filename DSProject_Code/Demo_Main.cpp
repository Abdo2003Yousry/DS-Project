#include "Battle.h"
#include "FileManager.h"

#include <iostream>
#include <fstream>   // ifstream (to read the output file back)
#include <string>
#include <cstdlib>   // srand
#include <ctime>     // time

// In silent mode we must stop the game even if it never ends by itself
// (example: the enemies cannot kill the towers and the towers cannot kill them).
// So we allow this number of extra time steps after the last enemy has arrived.
const int MaxExtraSteps = 5000;

// ----------------------------------------------------------------------------
// Asks the user to choose the program mode.
// Returns 1 for interactive mode (play) and 2 for silent mode (output file only)
// ----------------------------------------------------------------------------
int AskForMode()
{
    std::string answer;

    while (true)
    {
        std::cout << "========== Castle Battle ==========\n";
        std::cout << "Choose the program mode:\n";
        std::cout << "  1 - Interactive mode (play: watch the battle step by step)\n";
        std::cout << "  2 - Silent mode      (no drawing, only the output file)\n";
        std::cout << "Your choice: ";
        std::getline(std::cin >> std::ws, answer);

        if (answer == "1")
            return 1;
        if (answer == "2")
            return 2;

        std::cout << "Please type 1 or 2.\n\n";   // wrong input, ask again
    }
}

// ----------------------------------------------------------------------------
// Silent mode: run all the time steps without any drawing.
// Uses Battle::StepOnce() which does one complete time step.
// ----------------------------------------------------------------------------
void RunSilentMode(Battle& game, const FileManager& fileManager)
{
    // Safety limit so the loop can never run forever
    int maxSteps = fileManager.GetLastArrivalTime() + MaxExtraSteps;
    int steps = 0;

    while (!fileManager.IsSimulationFinished(game) && steps < maxSteps)
    {
        game.StepOnce();     // one complete time step of the battle
        steps++;
    }

    std::cout << "Silent simulation finished after " << steps << " time steps.\n";
}

// ----------------------------------------------------------------------------
// Prints the result of the game in the console (the same word that is written
// in the output file).
// ----------------------------------------------------------------------------
void PrintResult(Battle& game, const FileManager& fileManager)
{
    GameStatus status = fileManager.CalculateGameStatus(game);

    if (status == GAME_WIN)
        std::cout << "Game is WIN\n";
    else if (status == GAME_LOSS)
        std::cout << "Game is LOSS\n";
    else
        std::cout << "Game is DRAWN\n";
}

// ----------------------------------------------------------------------------
// Reads the output file back and prints all its lines in the console (cmd),
// so the user can see the results without opening the file.
// ----------------------------------------------------------------------------
void PrintOutputFileInConsole(const std::string& filename)
{
    std::ifstream in(filename.c_str());
    if (!in.is_open())
    {
        std::cout << "Could not open " << filename << " to print it.\n";
        return;
    }

    std::cout << "\n========== Content of " << filename << " ==========\n";

    std::string line;
    while (std::getline(in, line))      // read the file line by line
        std::cout << line << "\n";

    std::cout << "==========================================\n";
}

// ----------------------------------------------------------------------------
// main
//   1) ask for the mode, the input file name and the output file name
//   2) load the input file
//   3) run the battle (interactive or silent)
//   4) write the output file (ALWAYS, in both modes)
// ----------------------------------------------------------------------------
int main()
{
    // 1) questions to the user
    int mode = AskForMode();

    std::string inputName;
    std::cout << "Enter the input file name (example: input.txt): ";
    std::getline(std::cin >> std::ws, inputName);

    std::string outputName;
    std::cout << "Enter the output file name (example: output.txt): ";
    std::getline(std::cin >> std::ws, outputName);

    // the towers use random numbers (ice fires), so start the random generator
    std::srand(static_cast<unsigned int>(std::time(0)));

    Battle* game = new Battle;
    FileManager fileManager;

    // 2) load the input file
    if (!fileManager.LoadInputFile(inputName, *game))
    {
        std::cout << "Input loading failed. Program stopped.\n";
        delete game;
        return 1;
    }
    if (fileManager.GetEnemyTotal() == 0)
    {
        std::cout << "The input file contains no enemies.\n";
        delete game;
        return 1;
    }

    // 3) run the battle in the chosen mode
    if (mode == 1)
        game->RunInteractive();             // with the GUI, click for each step
    else
        RunSilentMode(*game, fileManager);  // no GUI

    PrintResult(*game, fileManager);

    // 4) write the output file (must be done BEFORE deleting the battle,
    //    because the battle deletes the enemies)
    if (fileManager.SaveOutputFile(outputName, *game))
    {
        std::cout << "Output file saved: " << outputName << "\n";
        PrintOutputFileInConsole(outputName);    // also show the file content in the console
    }
    else
        std::cout << "Could not save the output file.\n";

    delete game;
    return 0;
}