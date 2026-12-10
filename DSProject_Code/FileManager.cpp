#include "FileManager.h"           // declaration of the FileManager class (this file implements it)
#include "Battle.h"                // Battle: receives the enemies / tower data and gives back the results
#include "Enemies/Fighter.h"       // Fighter class: created for enemy type 1
#include "Enemies/Healer.h"        // Healer class: created for enemy type 2
#include "Enemies/Freezer.h"       // Freezer class: created for enemy type 3
#include "Enemies/Poisoner.h"      // Poisoner class: created for enemy type 4
#include "Enemies/Berserker.h"      // Poisoner class: created for enemy type 5
#include "Enemies/Leech.h"      // Poisoner class: created for enemy type 6

#include <fstream>                 // ifstream / ofstream: read the input file and write the output file
#include <iostream>                // cout: prints the error messages in the console
#include <iomanip>                 // setprecision: number of digits after the decimal point in the output file
#include <cctype>                  // toupper(): accepts small and capital region letters
using namespace std;               

// ============================================================================
//  Constructor
// ============================================================================
// Constructor: prepares an empty FileManager. EnemyTotal and LastArrivalTime
// start at zero and all the places of the AllEnemies array are set to null, so
// no enemy is remembered until LoadInputFile reads the input file.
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

// CharToRegion: converts the region letter of the input file to the REGION enum.
// 'A', 'B', 'C' and 'D' (small or capital letters, because of toupper) give
// A_REG, B_REG, C_REG and D_REG. Any other character is not a valid region and
// the function returns -1, which makes LoadInputFile reject the enemy record.
int FileManager::CharToRegion(char regionChar) const
{
    switch (static_cast<char>(toupper(static_cast<unsigned char>(regionChar))))
    {
    case 'A': return A_REG;
    case 'B': return B_REG;
    case 'C': return C_REG;
    case 'D': return D_REG;
    default:  return -1;
    }
}

//load inputfile () responsbility
//1-Open the input file.
//2-Read tower information.
//3-Read enemy information.
//4-Validate the information.
//5-Create the correct enemy objects.
//6-Add the enemies to Battle.
//7-Save their pointers in AllEnemies.

// LoadInputFile: reads the whole input file, creates the enemies and gives them
// to the Battle. Returns true if the file is valid; on the first problem it
// prints the reason with cout and returns false.
// File format:
//    line 1      : TH N TP   (tower health, max enemies per step, tower power)
//    other lines : S TYP T H POW RLD REG   (one line per enemy)
//    last line   : -1
// Steps:
//   1) open the file and read the first line; TH, N and TP must be positive
//   2) keep reading enemy records until the -1 marker. For every record check:
//      the type is 1..4, the values are not negative (health must be > 0), the
//      region letter is valid, the arrival time is not smaller than the previous
//      one (the file must be sorted), the ID was not used before (the used IDs
//      are kept in a LinkedList) and the number of enemies is <= MaxEnemyCount
//   3) create the correct derived enemy with new (1 fighter, 2 healer, 3 freezer,
//      4 poisoner) with its own color, set its state to Inactive and give it to
//      Battle::AddInactiveEnemy. From now on Battle OWNS the enemy; FileManager
//      only stores its pointer in AllEnemies to write the statistics later
//   4) after the loop the -1 marker must have been found and the healers must
//      not be more than 20% of all the enemies
//   5) finally the tower data is given to the Battle (SetTowersData)
// The enemies that were already given to the Battle when an error happens are
// deleted later by the Battle destructor.
bool FileManager::LoadInputFile(const string& filename, Battle& battle)
{
    // start from a clean memory list (in case the function is called twice)
    EnemyTotal = 0;
    LastArrivalTime = 0;

    ifstream input(filename.c_str());
    if (!input.is_open())
    {
        cout << "Cannot open input file: " << filename << "\n";
        return false;
    }

    // ---- 1) first line: tower data ----
    double towerHealth, towerPower;
    int maxEnemies;

    //The extraction operator >> reads data from the file and stores it in a variable.
    if (!(input >> towerHealth >> maxEnemies >> towerPower) ||
        towerHealth <= 0 || maxEnemies <= 0 || towerPower <= 0)
    {
        cout << "Invalid header. Expected: TH N TP (all positive).\n";
        return false;
    }

    // ---- 2) the enemies lines ----
    LinkedList<int> usedIDs;      // to make sure no ID is repeated(Stores IDs that have already appeared.)
    int lastArrival = -1;         // to make sure the file is sorted by arrival time(Stores the previous enemy's arrival time.)
    int id, type, arrivalTime, power, reloadPeriod;
    double health;
    char regionChar;
    int healers = 0;
    bool markerFound = false;     // did we see the final -1 ?

    while (input >> id)//"Keep reading an ID from the file while reading succeeds."
    {
        if (id == -1)             // end of the file
        {
            markerFound = true;
            break;
        }
        //Remember, we already read the enemy ID.Now we read the remaining six values.
        if (!(input >> type >> arrivalTime >> health >> power >> reloadPeriod >> regionChar))
        {
            cout << "Malformed enemy record for ID " << id << ".\n";
            return false;
        }

        const int region = CharToRegion(regionChar);//CharToRegion('A') Returns A_REG. We store the result in int region.
        if (id < 0 || type < 1 || type > 6 || arrivalTime < 0 ||
            health <= 0 || power < 0 || reloadPeriod < 0 || region < 0)
        {
            cout << "Invalid data in enemy record ID " << id << ".\n";
            return false;
        }
        if (arrivalTime < lastArrival)
        {
            cout << "Enemy records must be sorted by arrival time.\n";
            return false;
        }

        // check that this ID was not used before
        Node<int>* used = usedIDs.getHead();
        while (used != 0 && used->getItem() != id)
            used = used->getNext();
        if (used != 0)
        {
            cout << "Duplicate enemy ID: " << id << "\n";
            return false;
        }
        if (usedIDs.getCount() >= MaxEnemyCount)
        {
            cout << "Input exceeds MaxEnemyCount (" << MaxEnemyCount << ").\n";
            return false;
        }

        // create the correct derived enemy (type 1 fighter, 2 healer, 3 freezer, 4 poisoner)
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
        else if (type == 3)
        {
            enemyColor = FREEZER_CLR;
            enemy = new Freezer(enemyColor, enemyRegion, id, arrivalTime,
                health, power, reloadPeriod);
        }
        else if (type == 4)
        {
            enemyColor = POISONER_CLR;
            enemy = new Poisoner(enemyColor, enemyRegion, id, arrivalTime,
                health, power, reloadPeriod);
        }
        else if (type == 5)
        {
            enemyColor = BERSERKER_CLR;
            enemy = new Berserker(enemyColor, enemyRegion, id, arrivalTime,
                health, power, reloadPeriod);
        }
        else    // type 6
        {
            enemyColor = LEECH_CLR;
            enemy = new Leech(enemyColor, enemyRegion, id, arrivalTime,
                health, power, reloadPeriod);
        }

        enemy->SetState(Inactive);
        if (type == 2)
            ++healers;

        // give the enemy to the battle (the battle becomes its owner)
        if (!battle.AddInactiveEnemy(enemy, arrivalTime))
        {
            delete enemy;
            cout << "Could not add enemy to Battle.\n";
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
        cout << "Input file must end with -1.\n";
        return false;
    }
    if (healers * 5 > usedIDs.getCount())    // healers must not exceed 20% of all enemies
    {
        cout << "Healers exceed 20% of the total enemies.\n";
        return false;
    }

    // ---- 3) give the tower data to the battle ----
    battle.SetTowersData(towerHealth, maxEnemies, towerPower);
    return true;
}

// ============================================================================
//  PHASE 2 : a)SIMULATION HELPERS
// ============================================================================

// GetEnemyTotal: returns the number of enemies that were loaded from the input
// file (the number of pointers stored in AllEnemies).
int FileManager::GetEnemyTotal() const
{
    return EnemyTotal;
}

// GetLastArrivalTime: returns the arrival time of the last enemy of the input
// file (the file is sorted, so it is the biggest arrival time).
int FileManager::GetLastArrivalTime() const
{
    return LastArrivalTime;
}

// IsSimulationFinished: tells main when to stop the silent-mode loop. It returns
// true when every enemy is killed (the number of Killed enemies equals the
// number of loaded enemies) or when all the towers of the castle are destroyed.
// Otherwise the simulation must continue.
bool FileManager::IsSimulationFinished(Battle& battle) const
{
    if (CountKilled() == EnemyTotal)
        return true;

    if (battle.GetCastle()->AreAllTowersDestroyed())
        return true;

    return false;
}

// CalculateGameStatus: decides the result of the game (see the "Game Rules" of
// the project document):
//    GAME_WIN   : all the enemies are killed
//    GAME_LOSS  : all the towers are destroyed
//    GAME_DRAWN : anything else
// It is used by the output file and by main to print the result.
GameStatus FileManager::CalculateGameStatus(Battle& battle) const
{
    if (CountKilled() == EnemyTotal)                  // all enemies are killed
        return GAME_WIN;

    if (battle.GetCastle()->AreAllTowersDestroyed())  // all towers are destroyed
        return GAME_LOSS;

    return GAME_DRAWN;                                // anything else
}

// ============================================================================
//  PHASE 2 :b) WRITING THE OUTPUT FILE - small helper functions
// ============================================================================

//Column	Name	            Meaning
//KTS    	Kill Time Step	    The time step at which the enemy died.kts=ArrivalTime + LifeTime
//S	        Sequence number	    The enemy's unique ID from the input file.
//FD	    First - Shot Delay	How long the enemy waited after arriving before a tower first shot it : FD = T_first_shot - T_arrival.
//KD	    Kill Delay	        How long it took from the first shot until the enemy died : KD = T_killed - T_first_shot.
//LT	    Lifetime	        The total time the enemy stayed alive after arriving : LT = FD + KD = T_killed - T_arrival.



// GetKillTime: returns KTS, the time step in which a killed enemy died:
//     KTS = ArrivalTime + LT       (because LT = KilledTime - ArrivalTime)
int FileManager::GetKillTime(const Enemy* e) const
{
    return e->GetArrivalTime() + e->GetLT();
}

// CountKilled: goes over all the loaded enemies (AllEnemies) and returns how many
// of them are in the Killed state.
int FileManager::CountKilled() const
{
    int count = 0;
    for (int i = 0; i < EnemyTotal; i++)
        if (AllEnemies[i]->GetState() == Killed)
            count++;
    return count;
}

// CollectKilled: copies the pointers of all the killed enemies from AllEnemies
// into the array killed[] (it must be big enough) and returns how many enemies
// were copied. The enemies themselves are not copied.
int FileManager::CollectKilled(Enemy* killed[]) const
{
    int count = 0;
    for (int i = 0; i < EnemyTotal; i++)
        if (AllEnemies[i]->GetState() == Killed)
            killed[count++] = AllEnemies[i];
    return count;
}

// Merge sort.
// Order required by the project document:
//   1) smaller KTS first
//   2) if KTS is equal, smaller FD first
//
// Idea of merge sort (divide and conquer):
//   1) split the array into two halves
//   2) sort each half (by calling the same function again = recursion)
//   3) merge the two sorted halves into one sorted array
// Complexity: O(n log n) time, O(n) extra memory (the 'temp' array).
// It is also STABLE: two equal enemies keep their old order.
void FileManager::SortKilled(Enemy* killed[], int size) const
{
    if (size < 2)               // 0 or 1 enemy is already sorted
        return;

    Enemy** temp = new Enemy * [size];     // helper array used while merging
    MergeSort(killed, temp, 0, size - 1);
    delete[] temp;
}

// MustComeAfter: the comparison used by the merge sort. Returns true if enemy a
// must be written AFTER enemy b in the output file: a has a bigger KTS, or the
// KTS is equal and a has a bigger FD. (The output must be sorted by KTS and, for
// the same KTS, by FD, both ascending.)
bool FileManager::MustComeAfter(const Enemy* a, const Enemy* b) const
{
    int ktsA = GetKillTime(a);
    int ktsB = GetKillTime(b);

    if (ktsA != ktsB)
        return ktsA > ktsB;             // the one killed later comes later

    return a->GetFD() > b->GetFD();     // same KTS: the bigger FD comes later
}

// MergeSort: recursive part of the merge sort. It sorts killed[left..right]: if
// the part has one enemy it is already sorted (stop of the recursion); otherwise
// it finds the middle, sorts the left half, sorts the right half and merges them.
// temp[] is the helper array used by Merge.
void FileManager::MergeSort(Enemy* killed[], Enemy* temp[], int left, int right) const
{
    if (left >= right)                  // only one enemy: nothing to sort (stop the recursion)
        return;

    int mid = (left + right) / 2;

    MergeSort(killed, temp, left, mid);         // sort the left half
    MergeSort(killed, temp, mid + 1, right);    // sort the right half
    Merge(killed, temp, left, mid, right);      // merge the two sorted halves
}

// Merge: merges the two sorted halves killed[left..mid] and killed[mid+1..right]
// into one sorted part. It repeatedly takes the smaller front enemy of the two
// halves (MustComeAfter decides) and puts it in temp[]; when one half is finished
// the rest of the other half is copied; at the end the merged part is copied back
// into killed[]. Taking the left enemy when it "does not have to come after" the
// right one keeps equal enemies in their old order (the sort is stable). O(n).
void FileManager::Merge(Enemy* killed[], Enemy* temp[], int left, int mid, int right) const
{
    int i = left;           // current position in the left half
    int j = mid + 1;        // current position in the right half
    int k = left;           // next free position in temp[]

    // take the smaller front enemy of the two halves each time
    while (i <= mid && j <= right)
    {
        // if the left enemy does NOT have to come after the right one, take the left one
        // (using "not after" instead of "before" keeps equal enemies in their old order)
        if (!MustComeAfter(killed[i], killed[j]))
            temp[k++] = killed[i++];
        else
            temp[k++] = killed[j++];
    }

    // one half is finished: copy what is left of the other half
    while (i <= mid)
        temp[k++] = killed[i++];
    while (j <= right)
        temp[k++] = killed[j++];

    // copy the merged part back into the original array
    for (int p = left; p <= right; p++)
        killed[p] = temp[p];
}

// ============================================================================
//  PHASE 2 :c) WRITING THE OUTPUT FILE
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
// SaveOutputFile: writes the output file exactly as the project document
// describes it. Returns false (and prints a message) if the file can not be
// created. Steps:
//   1) collect the killed enemies and sort them (KTS, then FD) with the merge sort
//   2) write one line "KTS S FD KD LT" for each killed enemy and add its FD and
//      KD to the sums used for the averages
//   3) write the total damage of each of the 4 towers (taken from the castle)
//   4) write "Game is WIN / LOSS / DRAWN"
//   5) write the statistics. WIN: total number of enemies. LOSS or DRAWN: number
//      of killed enemies and number of alive enemies (active + inactive). In all
//      cases the average First-Shot Delay and the average Kill Delay of the killed
//      enemies (0 if nobody was killed, to avoid dividing by zero)
// Numbers are written with 2 digits after the decimal point. It must be called
// BEFORE the Battle is deleted, because the Battle deletes the enemies.
bool FileManager::SaveOutputFile(const string& filename, Battle& battle) const
{
    ofstream out(filename.c_str());
    if (!out.is_open())
    {
        cout << "Cannot create output file: " << filename << "\n";
        return false;
    }
    // fixed (It is a built-in I/O manipulator in C++.It is defined in the <iomanip> header.)
    // Displays floating - point numbers in fixed - point notation.Shows digits after the decimal point.

    // setprecision(2)
    // Sets the number of digits after the decimal point to 2 when used with fixed.
    out << fixed << setprecision(2);   // numbers with 2 digits after the point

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
