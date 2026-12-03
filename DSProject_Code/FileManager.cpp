#include "FileManager.h"
#include "Battle.h"
#include "Enemies/Fighter.h"
#include "Enemies/Healer.h"
#include "Enemies/Freezer.h"

#include <fstream>
#include <iostream>
#include <iomanip>      // setprecision, fixed
#include <cctype>

// ============================================================================
//  Constructor
// ============================================================================
FileManager::FileManager()
{
    EnemyTotal = 0;
    LastArrivalTime = 0;

    // no enemy is stored at the start
    for (int i = 0; i < MaxEnemyCount; i++)
        AllEnemies[i] = 0;
}

// ============================================================================
//  PHASE 1 : READING THE INPUT FILE
// ============================================================================

// Converts 'A','B','C','D' (small or capital) to the REGION enum.
// Returns -1 if the letter is not a valid region.
int FileManager::CharToRegion(char regionChar) const
{
    switch (static_cast<char>(std::toupper(static_cast<unsigned char>(regionChar))))
    {
    case 'A': return A_REG;
    case 'B': return B_REG;
    case 'C': return C_REG;
    case 'D': return D_REG;
    default:  return -1;
    }
}

// Reads the whole input file.
//   Line 1      : TH N TP            (tower health, max enemies per step, tower power)
//   Other lines : S TYP T H POW RLD REG   (one line per enemy)
//   Last line   : -1
// Every enemy is created once, given to the Battle, and its pointer is also
// remembered in AllEnemies[] so we can write the statistics later.
bool FileManager::LoadInputFile(const std::string& filename, Battle& battle)
{
    // start from a clean memory list (in case the function is called twice)
    EnemyTotal = 0;
    LastArrivalTime = 0;

    std::ifstream input(filename.c_str());
    if (!input.is_open())
    {
        std::cerr << "Cannot open input file: " << filename << "\n";
        return false;
    }

<<<<<<< Updated upstream
    double towerHealth;
    int maxEnemies, towerPower;
=======
    // ---- 1) first line: tower data ----
    double towerHealth, towerPower;
    int maxEnemies;
>>>>>>> Stashed changes
    if (!(input >> towerHealth >> maxEnemies >> towerPower) ||
        towerHealth <= 0 || maxEnemies <= 0 || towerPower <= 0)
    {
        std::cerr << "Invalid header. Expected: TH N TP (all positive).\n";
        return false;
    }

    // ---- 2) the enemies lines ----
    LinkedList<int> usedIDs;      // to make sure no ID is repeated
    int lastArrival = -1;         // to make sure the file is sorted by arrival time
    int id, type, arrivalTime, power, reloadPeriod;
    double health;
    char regionChar;
<<<<<<< Updated upstream
    bool markerFound = false;
=======
    int healers = 0;
    bool markerFound = false;     // did we see the final -1 ?
>>>>>>> Stashed changes

    while (input >> id)
    {
        if (id == -1)             // end of the file
        {
            markerFound = true;
            break;
        }

        if (!(input >> type >> arrivalTime >> health >> power >> reloadPeriod >> regionChar))
        {
            std::cerr << "Malformed enemy record for ID " << id << ".\n";
            return false;
        }

        const int region = CharToRegion(regionChar);
        if (id < 0 || type < 1 || type > 3 || arrivalTime < 0 ||
            health <= 0 || power < 0 || reloadPeriod < 0 || region < 0)
        {
            std::cerr << "Invalid data in enemy record ID " << id << ".\n";
            return false;
        }
        if (arrivalTime < lastArrival)
        {
            std::cerr << "Enemy records must be sorted by arrival time.\n";
            return false;
        }

        // check that this ID was not used before
        Node<int>* used = usedIDs.getHead();
        while (used != 0 && used->getItem() != id)
            used = used->getNext();
        if (used != 0)
        {
            std::cerr << "Duplicate enemy ID: " << id << "\n";
            return false;
        }
        if (usedIDs.getCount() >= MaxEnemyCount)
        {
            std::cerr << "Input exceeds MaxEnemyCount (" << MaxEnemyCount << ").\n";
            return false;
        }

        // create the correct derived enemy (type 1 fighter, 2 healer, 3 freezer)
        REGION enemyRegion = static_cast<REGION>(region);
        color enemyColor = FIGHTER_CLR;
        Enemy* enemy = 0;

        if (type == 1)
            enemy = new Fighter(enemyColor, enemyRegion, id, arrivalTime,
                health, power, reloadPeriod);
        else if (type == 2)
        {
            enemyColor = HEALER_CLR;
            enemy = new Healer(enemyColor, enemyRegion, id, arrivalTime,
                health, power, reloadPeriod);
        }
        else
        {
            enemyColor = GREEN;
            enemy = new Freezer(enemyColor, enemyRegion, id, arrivalTime,
                health, power, reloadPeriod);
        }

        enemy->SetState(Inactive);
<<<<<<< Updated upstream
=======
        if (type == 2)
            ++healers;

        // give the enemy to the battle (the battle becomes its owner)
>>>>>>> Stashed changes
        if (!battle.AddInactiveEnemy(enemy, arrivalTime))
        {
            delete enemy;
            std::cerr << "Could not add enemy to Battle.\n";
            return false;
        }

        // remember the pointer (NOT the owner) for the output file
        AllEnemies[EnemyTotal++] = enemy;

        usedIDs.insertEnd(id);
        lastArrival = arrivalTime;
        LastArrivalTime = arrivalTime;
    }

    if (!markerFound)
    {
        std::cerr << "Input file must end with -1.\n";
        return false;
    }
<<<<<<< Updated upstream

=======
    if (healers * 5 > usedIDs.getCount())    // healers must not exceed 20% of all enemies
    {
        std::cerr << "Healers exceed 20% of the total enemies.\n";
        return false;
    }

    // ---- 3) give the tower data to the battle ----
>>>>>>> Stashed changes
    battle.SetTowersData(towerHealth, maxEnemies, towerPower);
    return true;
}

// ============================================================================
//  PHASE 2 : SIMULATION HELPERS
// ============================================================================

int FileManager::GetEnemyTotal() const
{
    return EnemyTotal;
}

int FileManager::GetLastArrivalTime() const
{
    return LastArrivalTime;
}

// The simulation is finished when:
//   (a) no enemy is left (all of them are killed), or
//   (b) all four towers are destroyed.
bool FileManager::IsSimulationFinished(Battle& battle) const
{
    if (CountKilled() == EnemyTotal)
        return true;

    if (battle.GetCastle()->AreAllTowersDestroyed())
        return true;

    return false;
}

// Decides how the game ended (see the "Game Rules" in the project document)
GameStatus FileManager::CalculateGameStatus(Battle& battle) const
{
    if (CountKilled() == EnemyTotal)                  // all enemies are killed
        return GAME_WIN;

    if (battle.GetCastle()->AreAllTowersDestroyed())  // all towers are destroyed
        return GAME_LOSS;

    return GAME_DRAWN;                                // anything else
}

// ============================================================================
//  PHASE 2 : WRITING THE OUTPUT FILE - small helper functions
// ============================================================================

// KTS (Kill Time Step) = ArrivalTime + LifeTime
// because LT = Tkilled - Tarrival
int FileManager::GetKillTime(const Enemy* e) const
{
    return e->GetArrivalTime() + e->GetLT();
}

// counts the enemies whose state is Killed
int FileManager::CountKilled() const
{
    int count = 0;
    for (int i = 0; i < EnemyTotal; i++)
        if (AllEnemies[i]->GetState() == Killed)
            count++;
    return count;
}

// copies the pointers of the killed enemies into 'killed[]'
// and returns how many enemies were copied
int FileManager::CollectKilled(Enemy* killed[]) const
{
    int count = 0;
    for (int i = 0; i < EnemyTotal; i++)
        if (AllEnemies[i]->GetState() == Killed)
            killed[count++] = AllEnemies[i];
    return count;
}

// Insertion sort (we do not use the STL).
// Order required by the project document:
//   1) smaller KTS first
//   2) if KTS is equal, smaller FD first
void FileManager::SortKilled(Enemy* killed[], int size) const
{
    for (int i = 1; i < size; i++)
    {
        Enemy* current = killed[i];
        int currentKTS = GetKillTime(current);
        int currentFD = current->GetFD();

        int j = i - 1;
        // shift the bigger enemies one place to the right
        while (j >= 0)
        {
            int kts = GetKillTime(killed[j]);
            int fd = killed[j]->GetFD();

            bool previousIsBigger = (kts > currentKTS) ||
                (kts == currentKTS && fd > currentFD);
            if (!previousIsBigger)
                break;

            killed[j + 1] = killed[j];
            j--;
        }
        killed[j + 1] = current;    // put the enemy in its correct place
    }
}

// ============================================================================
//  PHASE 2 : WRITING THE OUTPUT FILE
// ============================================================================
//
//  Output file layout:
//
//    KTS S FD KD LT                         <- one line for each killed enemy
//    ...
//    T1_Total_Damage T2_Total_Damage T3_Total_Damage T4_Total_Damage
//    <four numbers>
//    Game is WIN / LOSS / DRAWN
//    <statistics>                           <- depends on the game result
//
bool FileManager::SaveOutputFile(const std::string& filename, Battle& battle) const
{
    std::ofstream out(filename.c_str());
    if (!out.is_open())
    {
        std::cerr << "Cannot create output file: " << filename << "\n";
        return false;
    }

    out << std::fixed << std::setprecision(2);   // numbers with 2 digits after the point

    // ---- 1) get the killed enemies and sort them ----
    Enemy** killed = 0;
    int killedCount = 0;
    if (EnemyTotal > 0)
    {
        killed = new Enemy * [EnemyTotal];
        killedCount = CollectKilled(killed);
        SortKilled(killed, killedCount);
    }

    // ---- 2) one line per killed enemy:  KTS S FD KD LT ----
    out << "KTS S FD KD LT\n";

    double sumFD = 0;      // to calculate the averages
    double sumKD = 0;
    for (int i = 0; i < killedCount; i++)
    {
        Enemy* e = killed[i];
        out << GetKillTime(e) << " "
            << e->GetID() << " "
            << e->GetFD() << " "
            << e->GetKD() << " "
            << e->GetLT() << "\n";

        sumFD += e->GetFD();
        sumKD += e->GetKD();
    }

    // ---- 3) total damage of each tower (caused by the attacking enemies) ----
    Castle* castle = battle.GetCastle();
    out << "T1_Total_Damage T2_Total_Damage T3_Total_Damage T4_Total_Damage\n";
    out << castle->GetTotalDamage(A_REG) << " "
        << castle->GetTotalDamage(B_REG) << " "
        << castle->GetTotalDamage(C_REG) << " "
        << castle->GetTotalDamage(D_REG) << "\n";

    // ---- 4) the result of the game ----
    GameStatus status = CalculateGameStatus(battle);
    if (status == GAME_WIN)
        out << "Game is WIN\n";
    else if (status == GAME_LOSS)
        out << "Game is LOSS\n";
    else
        out << "Game is DRAWN\n";

    // ---- 5) statistics ----
    // averages are calculated for the killed enemies only
    // (if nobody is killed we write 0 to avoid dividing by zero)
    double avgFD = 0;
    double avgKD = 0;
    if (killedCount > 0)
    {
        avgFD = sumFD / killedCount;
        avgKD = sumKD / killedCount;
    }

    if (status == GAME_WIN)
    {
        out << "Total Enemies = " << EnemyTotal << "\n";
    }
    else    // LOSS or DRAWN
    {
        out << "Number of killed enemies = " << killedCount << "\n";
        out << "Number of alive enemies = " << (EnemyTotal - killedCount) << "\n";
    }
    out << "Average First-Shot Delay = " << avgFD << "\n";
    out << "Average Kill Delay = " << avgKD << "\n";

    delete[] killed;       // deleting a null pointer is safe
    out.close();
    return true;
}