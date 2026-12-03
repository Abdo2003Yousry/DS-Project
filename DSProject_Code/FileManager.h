#pragma once

#include <string>
#include "Data_structure/LinkedList.h"
#include "Defs.h"

class Battle;
class Enemy;

// ============================================================================
//  FileManager
//  ---------------------------------------------------------------------------
//  This class does ALL the file work of the project:
//
//    Phase 1 : LoadInputFile()   -> reads the input file and creates the enemies
//    Phase 2 : SaveOutputFile()  -> writes the output file (results + statistics)
//
//  Besides that, it helps the main function to know:
//    - when the simulation is finished   (IsSimulationFinished)
//    - how the game ended                (CalculateGameStatus: WIN / LOSS / DRAWN)
//
//  IMPORTANT IDEA:
//  While loading the input file, FileManager keeps a "memory list" of pointers
//  to every enemy it creates. It does NOT own them (Battle is the owner and
//  deletes them), it only remembers where they are. Later, when the battle is
//  over, FileManager looks at these enemies to find the killed ones and writes
//  their statistics (FD, KD, LT) to the output file.
//
//  So: call SaveOutputFile() BEFORE the Battle object is deleted!
// ============================================================================
class FileManager
{
private:
    // ----- Data members -----------------------------------------------------

    // Pointers to every enemy loaded from the input file (NOT owned by us).
    // We do not use the STL, so a simple fixed-size array is used.
    Enemy* AllEnemies[MaxEnemyCount];
    int    EnemyTotal;          // how many enemies are stored in AllEnemies
    int    LastArrivalTime;     // arrival time of the last enemy in the file

    // ----- Helper functions for reading -------------------------------------

    // Converts the region letter ('A'..'D') to the REGION enum, -1 if invalid
    int CharToRegion(char regionChar) const;

    // ----- Helper functions for writing -------------------------------------

    // Time step at which a killed enemy died (KTS = ArrivalTime + LT)
    int GetKillTime(const Enemy* e) const;

    // Number of enemies that are killed
    int CountKilled() const;

    // Fills 'killed[]' with the killed enemies and returns how many they are
    int CollectKilled(Enemy* killed[]) const;

    // Sorts 'killed[]' by KTS (ascending). Same KTS -> sorted by FD (ascending)
    void SortKilled(Enemy* killed[], int size) const;

public:
    FileManager();

    // ----- Phase 1 : reading ------------------------------------------------

    // Reads the input file, creates the enemies and gives them to the battle.
    // Returns false (and prints the reason) if the file is not valid.
    bool LoadInputFile(const std::string& filename, Battle& battle);

    // ----- Phase 2 : simulation helpers -------------------------------------

    // Total number of enemies that were loaded
    int GetEnemyTotal() const;

    // Arrival time of the last enemy (used by main to stop an endless game)
    int GetLastArrivalTime() const;

    // true when the game can stop: every enemy is killed OR every tower is destroyed
    bool IsSimulationFinished(Battle& battle) const;

    // WIN  : all enemies are killed
    // LOSS : all towers are destroyed
    // DRAWN: anything else
    GameStatus CalculateGameStatus(Battle& battle) const;

    // ----- Phase 2 : writing ------------------------------------------------

    // Writes the output file exactly as the project document describes.
    // Returns false if the file could not be created.
    bool SaveOutputFile(const std::string& filename, Battle& battle) const;
};
