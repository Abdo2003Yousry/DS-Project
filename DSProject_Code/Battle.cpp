#include "Battle.h"
#include "Enemies/Fighter.h"
#include "Enemies/Healer.h"
#include "Enemies/Freezer.h"
#include "FileManager.h"
#include "GUI/GUI.h"
#include <string>
#include <iostream>
#include <cstdlib>   // rand, srand
#include <ctime>     // time
#include <sstream>
using namespace std;  

// ---------------------------------------------------------------------------
// Small helper functions used only inside this file (they are not part of Battle)
// ---------------------------------------------------------------------------

// ReconstructAllTowers (helper used only inside this file): bonus feature. It
// collects the pointers of the 4 towers of the castle into an array and calls
// Tower::ReconstructTowers, which lets every low-health tower share health with
// the healthy towers (the real work is done inside Tower).
static void ReconstructAllTowers(Castle& castle)
{
    Tower* towers[NoOfRegions];
    for (int r = A_REG; r <= D_REG; ++r)
        towers[r] = castle.GetTower(static_cast<REGION>(r));

    Tower::ReconstructTowers(towers, NoOfRegions);
}

// GetTowerHealths (helper used only inside this file): copies the current health
// of the 4 towers (A, B, C, D) into the healths[] array, so the GUI can write
// them inside the castle.
static void GetTowerHealths(Castle& castle, double healths[])
{
    for (int r = A_REG; r <= D_REG; ++r)
        healths[r] = castle.GetTowerHealth(static_cast<REGION>(r));
}

// GameStatusToText (helper used only inside this file): converts the result of
// the game to the word that is shown to the user: "WIN", "LOSS" or "DRAWN".
static string GameStatusToText(GameStatus status)
{
    if (status == GAME_WIN)
        return "WIN";
    if (status == GAME_LOSS)
        return "LOSS";
    return "DRAWN";
}

// Constructor: starts a new battle. The counters (EnemyCount, TotalEnemies,
// TimeStep) are zero, the killed counter of every region is zero and the drawing
// array points to nothing. The enemy lists, the killed list and the castle are
// created empty automatically.
Battle::Battle() : EnemyCount(0), TotalEnemies(0), TimeStep(0)
{
    for (int i = 0; i < NoOfRegions; i++)
        KilledCount[i] = 0;          // no killed enemies at the start

    for (int j = 0; j < MaxEnemyCount; j++)
        BEnemiesForDraw[j] = nullptr;   // no enemy to draw at the start
}

// Destructor: Battle is the owner of all the enemies, so it deletes every enemy
// that is still stored in any list (ClearAllEnemies). FileManager::SaveOutputFile
// must therefore be called BEFORE the Battle object is deleted.
Battle::~Battle()
{
    ClearAllEnemies();
}


// AddInactiveEnemy: called by FileManager for every enemy read from the input
// file. It refuses (returns false) a null pointer, a negative arrival time or
// more than MaxEnemyCount enemies. Otherwise the enemy is put at the rear of the
// InactiveEnemies queue (the file is sorted by arrival time, so the front of the
// queue is always the next enemy to arrive), TotalEnemies is increased and true
// is returned. The enemy is allocated once and only its pointer is stored.
bool Battle::AddInactiveEnemy(Enemy* Ptr, int arrivalTime)
{
    if (Ptr == 0 || arrivalTime < 0 || TotalEnemies >= MaxEnemyCount)
        return false;

    InactiveEnemies.enqueue(Ptr);
    ++TotalEnemies;
    return true;
}

// AddEnemy: a shortcut that adds an enemy using its own arrival time. A null
// pointer is ignored; otherwise it calls AddInactiveEnemy.
void Battle::AddEnemy(Enemy* Ptr)
{
    if (Ptr != 0)
        AddInactiveEnemy(Ptr, Ptr->GetArrivalTime());
}

// SetTowersData: passes the tower data of the first line of the input file (TH, N,
// TP) to the castle, which gives them to the 4 towers.
void Battle::SetTowersData(double health, int maxEnemies, double towerPower)
{
    BCastle.SetTowersData(health, maxEnemies, towerPower);
}

// GetCastle: returns a pointer to the castle of the battle, so other classes (for
// example FileManager) can read the tower damage or check if the towers are
// destroyed.
Castle* Battle::GetCastle()
{
    return &BCastle;
}


// GetActiveCount: returns the total number of active enemies in all the regions
// (the sum of the counts of the 4 active lists).
int Battle::GetActiveCount() const
{
    int total = 0;
    for (int region = A_REG; region <= D_REG; ++region)
        total += ActiveEnemies[region].getCount();
    return total;
}


// RefreshDrawingArray: rebuilds the BEnemiesForDraw array that the GUI needs. It
// walks over the active list of every region and stores in the array a pointer to
// each active enemy (the enemies are NOT copied or re-allocated), and sets
// EnemyCount to the number of stored pointers (never more than MaxEnemyCount).
// It must be called after the enemies changed and before drawing.
void Battle::RefreshDrawingArray()
{
    EnemyCount = 0;
    for (int region = A_REG; region <= D_REG; ++region)
    {
        Node<Enemy*>* current = ActiveEnemies[region].getHead();
        while (current != 0 && EnemyCount < MaxEnemyCount)
        {
            BEnemiesForDraw[EnemyCount++] = current->getItem();
            current = current->getNext();
        }
    }
}

// CountActiveOfType: counts the active enemies of the given type inside the given
// region by walking over the active list of that region. Used by the status bar.
int Battle::CountActiveOfType(REGION region, enemyType type) const
{
    int total = 0;
    for (Node<Enemy*>* p = ActiveEnemies[region].getHead(); p != 0; p = p->getNext())
        if (p->getItem()->GetType() == type)
            ++total;
    return total;
}

// PrintStatus: builds the text of the status bar and gives it to the GUI. The
// first line is the time step. Then there is one line for each region with: the
// health of its tower, the number of active enemies (fighters, healers, freezers
// and poisoners) and the number of enemies killed so far in that region.
void Battle::PrintStatus(GUI* pGUI) const
{
    string lines[NoOfRegions + 1];

    ostringstream header;
    header << "Time Step: " << TimeStep << "   (click to go to the next step)";
    lines[0] = header.str();

    for (int region = A_REG; region <= D_REG; ++region)
    {
        REGION r = static_cast<REGION>(region);
        ostringstream line;
        line << "Region " << static_cast<char>('A' + region)
            << " | Tower Health: " << BCastle.GetTowerHealth(r)
            << " | Active: " << ActiveEnemies[region].getCount()
            << " (Fighters: " << CountActiveOfType(r, Fighter_Type)
            << ", Healers: " << CountActiveOfType(r, Healer_Type)
            << ", Freezers: " << CountActiveOfType(r, Freezer_Type)
            << ", Poisoners: " << CountActiveOfType(r, Poisoner_Type)
            << ", Berserkers: " << CountActiveOfType(r, Berserker_Type)
            << ", Leeches: " << CountActiveOfType(r, Leech_Type)
            << ") | Killed: " << KilledCount[region];
        lines[region + 1] = line.str();
    }

    pGUI->PrintStatusLines(lines, NoOfRegions + 1);
}



// RunStep: one complete time step of the game WITH drawing (interactive mode).
//   1) release the frozen towers and apply the poison on the towers
//   2) move the enemies that were already active
//   3) activate the enemies that arrive now (they stay at 60 meters this step)
//   4) transport the enemies of destroyed towers to the next alive region
//   5) the enemies act (fighters damage, freezers freeze, healers heal, ...)
//   6) the towers fire at the enemies
//   7) move the killed enemies to the killed list
//   8) bonus: reconstruct the low-health towers
//   9) refresh the drawing array, draw the enemies, the time step, the tower health
//      and the status bar
//  10) wait for a mouse click before the next time step
// The caller increases TimeStep after this function returns.
void Battle::RunStep(GUI* pGUI)
{
    // 1. Release towers frozen in the previous step
    UpdateTowersFreeze();
    ApplyTowersPoison();
    // 2. Move enemies that were already active
    MoveEnemies();

    // 3. Activate newly arrived enemies
    // They arrive at distance 60 and don't move in this step
    MoveArrivedEnemies();

    // 4. Transport enemies if their region's tower is destroyed
    TransportEnemies();

    // 5. Enemies perform their actions (attack, freeze, heal)
    EnemiesAct();

    // 6. Towers attack enemies
    TowersFire();

    // 7. Collect dead enemies
    CollectKilledEnemies();

    // 7.5 Bonus: towers with low health (< 20%) take health from the healthy towers
    ReconstructAllTowers(BCastle);

    // 8. Update the array of pointers used by the GUI
    RefreshDrawingArray();

    // 9. Draw enemies, write the words (time step + tower health) and update the status bar
    pGUI->DrawBattle(BEnemiesForDraw, EnemyCount);
    double towerHealths[NoOfRegions];
    GetTowerHealths(BCastle, towerHealths);
    pGUI->DrawBattleInfo(TimeStep, towerHealths);
    PrintStatus(pGUI);
    pGUI->DrawRunningMessage("Draw");     // shown until the game ends
    // (after PrintStatus, because it clears the status bar)

// 10. Wait for a mouse click to proceed to the next step
    Point click;
    pGUI->GetPointClicked(click);
}

// RunSimulation: an older all-in-one driver of the simulation. It asks the user
// for the input file name, loads the file with FileManager (stops if loading
// fails or the file has no enemies), starts the random numbers, creates the GUI
// and repeats RunStep until IsGameOver() is true. Then it gets the result of the
// game, deletes the GUI and deletes all the enemies. It does not write the output
// file. The final main function does not call it; it uses RunInteractive() or
// StepOnce() instead.
void Battle::RunSimulation()
{

    cout << "===== Castle Battle - Phase 2 =====\n";
    cout << "Enter input file name (example: input.txt): ";
    string filename;
    cin >> filename;

    // ---- load towers data and enemies from the file ----
    FileManager fileManager;
    if (!fileManager.LoadInputFile(filename, *this))
    {
        cout << "Input loading failed. Simulation stopped.\n";
        return;
    }

    if (TotalEnemies == 0)
    {
        cout << "The input file contains no enemies.\n";
        return;
    }

    // start random numbers 
    srand(static_cast<unsigned int>(time(0)));

    GUI* pGUI = new GUI;

    // Time starts at zero so enemies whose arrival time is zero are handled.
 // TEMP condition until IsGameOver() is written (Person B)
    while (!IsGameOver())
    {
        RunStep(pGUI);
        ++TimeStep;
    }

    // the game is over: WIN / LOSS / DRAWN 
    GameStatus status = GetGameStatus();

    //write the output file using status, GetKilledEnemies(), GetTotalEnemies()

    (void)status;     // when you write output file remove this line

    delete pGUI;
    ClearAllEnemies();
}




// MoveArrivedEnemies: activates the enemies whose arrival time has come. While the
// enemy at the front of the InactiveEnemies queue has ArrivalTime <= TimeStep it
// is dequeued (the queue is sorted by arrival time, so the loop stops at the first
// enemy that has not arrived). If the tower of its region is already destroyed
// the enemy is sent to the next alive region. Its state becomes Active and it is
// added to the end of the active list of its region.
void Battle::MoveArrivedEnemies()
{
    Enemy* e;

    while (InactiveEnemies.peek(e) && e->GetArrivalTime() <= TimeStep)
    {
        InactiveEnemies.dequeue(e);

        // if its tower is destroyed, it attacks the next alive region
        REGION oldRegion = e->GetRegion();
        if (BCastle.IsTowerDestroyed(oldRegion))
        {
            REGION newRegion = BCastle.GetNextAliveRegion(oldRegion);
            e->SetRegion(newRegion);
        }


        e->SetState(Active);
        ActiveEnemies[e->GetRegion()].insertEnd(e);
    }
}





// TransportEnemies: for every region whose tower is destroyed, ALL the active
// enemies of that region are moved to the next alive region (clockwise, A -> B ->
// C -> D -> A, skipping destroyed towers). Each enemy keeps the distance it had
// reached. If all the towers are destroyed nothing is moved.
void Battle::TransportEnemies()
{
    for (int r = 0; r < NoOfRegions; r++)
    {
        REGION from = (REGION)r;

        if (!BCastle.IsTowerDestroyed(from))
            continue;                              // tower alive, nothing to do

        REGION to = BCastle.GetNextAliveRegion(from);
        if (to == from)
            continue;                              // all towers destroyed, skip

        Enemy* e;
        while (ActiveEnemies[from].removeFirst(e)) // take every enemy of this region
        {
            e->SetRegion(to);                        // distance stays the same
            ActiveEnemies[to].insertEnd(e);
        }
    }
}





// KillEnemy: moves one dead enemy out of the game. It is removed from the active
// list of its region, its state becomes Killed and its kill time is set to the
// current time step. It is inserted into the KilledEnemies priority queue with the
// priority -(TimeStep * 100000 + FD), so the smallest kill time (and then the
// smallest FD) comes out first, and the killed counter of its region is
// increased. The enemy object is not deleted (it is deleted later by Battle).
void Battle::KillEnemy(Enemy* e)
{
    ActiveEnemies[e->GetRegion()].remove(e);   // remove from active list

    e->SetState(Killed);
    e->SetKilledTime(TimeStep);

    // smaller KTS leaves first, if equal then smaller FD
    KilledEnemies.insert(e, -(double)(TimeStep * 100000 + e->GetFD()));

    KilledCount[e->GetRegion()]++;             // per region
}




// ClearAllEnemies: deletes every enemy that Battle still owns: first the enemies
// that never arrived (inactive queue), then the active enemies of each region and
// finally the killed enemies. Every enemy is stored in exactly one of these
// containers, so each one is deleted exactly once. The drawing counter is reset.
void Battle::ClearAllEnemies()
{

    Enemy* e;

    // 1) enemies that never arrived
    while (InactiveEnemies.dequeue(e))
        delete e;

    // 2) active enemies, list of each region
    for (int r = 0; r < NoOfRegions; r++)
        while (ActiveEnemies[r].removeFirst(e))
            delete e;

    // 3) killed enemies
    while (KilledEnemies.extractMax(e))
        delete e;

    EnemyCount = 0;
}



//abdelrhman
// UpdateTowersFreeze: called at the start of every time step. It releases every
// tower that was frozen in the previous step (a freeze lasts one time step).
void Battle::UpdateTowersFreeze()
{
    for (int r = A_REG; r <= D_REG; ++r)
        BCastle.GetTower(static_cast<REGION>(r))->UpdateFreezeState();
}


// MoveEnemies: moves every active enemy of every region one step toward its tower
// by calling Enemy::Move. Frozen enemies and the slower movement of enemies below
// half health are handled inside Enemy::Move.
void Battle::MoveEnemies()
{
    for (int r = A_REG; r <= D_REG; ++r)
    {
        for (Node<Enemy*>* p = ActiveEnemies[r].getHead(); p != nullptr; p = p->getNext())
            p->getItem()->Move(TimeStep);
    }
}


// IsGameOver: returns true when the simulation must stop: either no enemy is
// left (the inactive queue is empty and there are no active enemies, so the game
// is won) or all the towers are destroyed (the game is lost).
bool Battle::IsGameOver() const
{
    // 1) no enemies left (nobody waiting, nobody fighting) => WIN
    if (InactiveEnemies.isEmpty() && GetActiveCount() == 0)
        return true;

    // 2) all towers are destroyed => LOSS
    if (BCastle.AreAllTowersDestroyed())
        return true;

    return false;
}


// GetKilledTotal: returns the number of enemies killed so far in all the regions
// (the sum of the 4 killed counters).
int Battle::GetKilledTotal() const
{
    int total = 0;
    for (int r = 0; r < NoOfRegions; r++)
        total += KilledCount[r];
    return total;
}


// GetGameStatus: decides the result of the game. GAME_WIN if all the enemies are
// killed, GAME_LOSS if all the towers are destroyed, and GAME_DRAWN otherwise.
GameStatus Battle::GetGameStatus() const
{
    if (GetKilledTotal() == TotalEnemies)
        return GAME_WIN;

    if (BCastle.AreAllTowersDestroyed())
        return GAME_LOSS;

    return GAME_DRAWN;
}


// GetTotalEnemies: returns the total number of enemies that were loaded from the
// input file.
int Battle::GetTotalEnemies() const
{
    return TotalEnemies;
}

// GetKilledEnemies: returns a COPY of the killed list (the function returns the
// queue by value, so the copy constructor of PriorityQueue is used). The caller
// can empty the copy with extractMax to read the enemies sorted by kill time and
// FD without changing the original list.
PriorityQueue<Enemy*> Battle::GetKilledEnemies() const
{
    return KilledEnemies;                        // without & after here (PriorityQueue<Enemy*>), c++ create copy 
}




// EnemiesAct: lets the active enemies act on the tower of their region. Regions
// whose tower is destroyed are skipped (their enemies will be transported). For
// each other region the active list is copied into an array (healers need it to
// find the enemies near them) and Act() is called for every enemy: fighters damage
// the tower, freezers throw ice, poisoners throw poison and healers heal a nearby
// enemy. Act() is virtual, so each enemy type does its own work. The temporary
// array is deleted at the end.
void Battle::EnemiesAct()
{
    for (int r = A_REG; r <= D_REG; ++r)
    {
        Tower* tower = BCastle.GetTower(static_cast<REGION>(r));
        if (tower->IsDestroyed())
            continue;                        // nothing to attack, TransportEnemies will move them

        int size;
        Enemy** arr = ActiveEnemies[r].toArray(size);   // healers need the enemies array
        if (arr == nullptr)
            continue;                        // empty region

        for (int i = 0; i < size; i++)
            arr[i]->Act(tower, arr, size, TimeStep);

        delete[] arr;
    }
}


// TowersFire: every tower fires at the highest-priority enemies of its own region
// (bullets or ice). The tower itself checks if it is destroyed or frozen.
void Battle::TowersFire()
{
    for (int r = A_REG; r <= D_REG; ++r)
        BCastle.GetTower(static_cast<REGION>(r))->Fire(ActiveEnemies[r], TimeStep);
}


// CollectKilledEnemies: goes over the active list of every region and moves every
// enemy whose health reached zero to the killed list (KillEnemy). The pointer to
// the next node is saved BEFORE the call, because KillEnemy deletes the current
// node of the list.
void Battle::CollectKilledEnemies()
{
    for (int r = A_REG; r <= D_REG; ++r)
    {
        Node<Enemy*>* p = ActiveEnemies[r].getHead();
        while (p != nullptr)
        {
            Enemy* e = p->getItem();
            p = p->getNext();          // save next BEFORE KillEnemy deletes this node

            if (e->IsKilled())
                KillEnemy(e);
        }
    }
}


// ============================================================================
//  PHASE 2 : RUN MODES
// ============================================================================

// StepOnce (SILENT MODE): does ONE complete time step without any drawing and
// without waiting for a mouse click, then moves the time forward by one. The
// order is: release frozen towers, apply poison, move the enemies, activate the
// arrived enemies, transport the enemies of destroyed towers, enemies act, towers
// fire, collect the killed enemies, reconstruct the low towers (bonus), refresh
// the drawing array and increase TimeStep. main calls it in a loop until the
// simulation is finished, so the whole game runs very quickly.
void Battle::StepOnce()
{
    UpdateTowersFreeze();
    ApplyTowersPoison();
    MoveEnemies();
    MoveArrivedEnemies();
    TransportEnemies();
    EnemiesAct();
    TowersFire();
    CollectKilledEnemies();
    ReconstructAllTowers(BCastle);   // bonus: low-health towers take health from the healthy ones

    RefreshDrawingArray();
    ++TimeStep;
}

// RunInteractive (INTERACTIVE MODE): runs the whole battle with the GUI. It
// creates the window, waits for a click to start and then repeats RunStep (draw,
// status bar, wait for a click) and increases TimeStep while there are enemies
// (not arrived yet or active) and at least one tower is alive. When the battle is
// over it draws the last state, shows the result of the game (WIN / LOSS /
// DRAWN), waits for a last click and closes the window. It does NOT ask for the
// input file name or load the file, because main and FileManager already did that
// before calling it.
void Battle::RunInteractive()
{
    GUI* pGUI = new GUI;     // creates the window
    Point click;             // stores the place where the user clicks

    pGUI->PrintMessage("Ready. Click to start.");
    pGUI->GetPointClicked(click);

    // keep going while there are enemies (not arrived yet, or active)
    // and at least one tower is still alive
    while ((!InactiveEnemies.isEmpty() || GetActiveCount() > 0)
        && !BCastle.AreAllTowersDestroyed())
    {
        RunStep(pGUI);       // one complete time step
        ++TimeStep;
    }

    // the battle is over: draw the last state, write the words and the final result
    RefreshDrawingArray();
    pGUI->DrawBattle(BEnemiesForDraw, EnemyCount);

    double towerHealths[NoOfRegions];
    GetTowerHealths(BCastle, towerHealths);
    int lastStep = (TimeStep > 0) ? TimeStep - 1 : 0;     // TimeStep was increased after the last step
    pGUI->DrawBattleInfo(lastStep, towerHealths);

    GameStatus status = GetGameStatus();
    pGUI->PrintMessage("Game is " + GameStatusToText(status) + ". Click to close the window.");
    pGUI->DrawGameResult(status);                          // big WIN / LOSS words (after PrintMessage, because it clears the status bar)
    pGUI->GetPointClicked(click);

    delete pGUI;     // closes the window
}

// ApplyTowersPoison: called at the start of every time step. Every tower takes the
// damage of the poison that is still active on it (Tower::ApplyPoison).
void Battle::ApplyTowersPoison()
{
    for (int r = A_REG; r <= D_REG; ++r)
        BCastle.GetTower(static_cast<REGION>(r))->ApplyPoison();
}