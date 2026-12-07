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

// ---------------------------------------------------------------------------
// Small helper functions used only inside this file (they are not part of Battle)
// ---------------------------------------------------------------------------

// Bonus: lets every low-health tower share health with the healthy towers
// (the real work is done by Tower::ReconstructTowers)
static void ReconstructAllTowers(Castle& castle)
{
    Tower* towers[NoOfRegions];
    for (int r = A_REG; r <= D_REG; ++r)
        towers[r] = castle.GetTower(static_cast<REGION>(r));

    Tower::ReconstructTowers(towers, NoOfRegions);
}

// Copies the health of the 4 towers (A, B, C, D) into healths[] for the GUI
static void GetTowerHealths(Castle& castle, double healths[])
{
    for (int r = A_REG; r <= D_REG; ++r)
        healths[r] = castle.GetTowerHealth(static_cast<REGION>(r));
}

// The word that describes the game result
static std::string GameStatusToText(GameStatus status)
{
    if (status == GAME_WIN)
        return "WIN";
    if (status == GAME_LOSS)
        return "LOSS";
    return "DRAWN";
}

Battle::Battle() : EnemyCount(0), TotalEnemies(0), TimeStep(0)
{
    for (int i = 0; i < NoOfRegions; i++)
        KilledCount[i] = 0;          // no killed enemies at the start

    for (int j = 0; j < MaxEnemyCount; j++)
        BEnemiesForDraw[j] = nullptr;   // no enemy to draw at the start
}

Battle::~Battle()
{
    ClearAllEnemies();
}


bool Battle::AddInactiveEnemy(Enemy* Ptr, int arrivalTime)
{
    if (Ptr == 0 || arrivalTime < 0 || TotalEnemies >= MaxEnemyCount)
        return false;

    InactiveEnemies.enqueue(Ptr);
    ++TotalEnemies;
    return true;
}

void Battle::AddEnemy(Enemy* Ptr)
{
    if (Ptr != 0)
        AddInactiveEnemy(Ptr, Ptr->GetArrivalTime());
}

void Battle::SetTowersData(double health, int maxEnemies, double towerPower)
{
    BCastle.SetTowersData(health, maxEnemies, towerPower);
}

Castle* Battle::GetCastle()
{
    return &BCastle;
}


int Battle::GetActiveCount() const
{
    int total = 0;
    for (int region = A_REG; region <= D_REG; ++region)
        total += ActiveEnemies[region].getCount();
    return total;
}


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

// number of active enemies of one type inside one region
int Battle::CountActiveOfType(REGION region, enemyType type) const
{
    int total = 0;
    for (Node<Enemy*>* p = ActiveEnemies[region].getHead(); p != 0; p = p->getNext())
        if (p->getItem()->GetType() == type)
            ++total;
    return total;
}

// time step, then one line per region:
// tower health, active enemies (fighters / healers / freezers), killed so far
void Battle::PrintStatus(GUI* pGUI) const
{
    std::string lines[NoOfRegions + 1];

    std::ostringstream header;
    header << "Time Step: " << TimeStep << "   (click to go to the next step)";
    lines[0] = header.str();

    for (int region = A_REG; region <= D_REG; ++region)
    {
        REGION r = static_cast<REGION>(region);
        std::ostringstream line;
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



// one time step of the game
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
// main function: load the file, repeat time steps, then finish
void Battle::RunSimulation()
{

    std::cout << "===== Castle Battle - Phase 2 =====\n";
    std::cout << "Enter input file name (example: input.txt): ";
    std::string filename;
    std::cin >> filename;

    // ---- load towers data and enemies from the file ----
    FileManager fileManager;
    if (!fileManager.LoadInputFile(filename, *this))
    {
        std::cout << "Input loading failed. Simulation stopped.\n";
        return;
    }

    if (TotalEnemies == 0)
    {
        std::cout << "The input file contains no enemies.\n";
        return;
    }

    // start random numbers 
    std::srand(static_cast<unsigned int>(std::time(0)));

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




// move enemies whose arrival time came from Inactive to Active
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





// transport enemies to next alive region when their tower is destroyed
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





// move one active enemy from its region list to the killed list
void Battle::KillEnemy(Enemy* e)
{
    ActiveEnemies[e->GetRegion()].remove(e);   // remove from active list

    e->SetState(Killed);
    e->SetKilledTime(TimeStep);

    // smaller KTS leaves first, if equal then smaller FD
    KilledEnemies.insert(e, -(double)(TimeStep * 100000 + e->GetFD()));

    KilledCount[e->GetRegion()]++;             // per region
}




// delete every enemy that Battle still owns 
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
// called at the start of every time step:
// release the towers that were frozen in the previous step
void Battle::UpdateTowersFreeze()
{
    for (int r = A_REG; r <= D_REG; ++r)
        BCastle.GetTower(static_cast<REGION>(r))->UpdateFreezeState();
}


// every active enemy moves one step toward its tower
// (frozen enemies and the slow-down below half health are handled inside Enemy::Move)
void Battle::MoveEnemies()
{
    for (int r = A_REG; r <= D_REG; ++r)
    {
        for (Node<Enemy*>* p = ActiveEnemies[r].getHead(); p != nullptr; p = p->getNext())
            p->getItem()->Move(TimeStep);
    }
}


// true when the simulation must stop (WIN or LOSS)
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


// total number of killed enemies in all regions
int Battle::GetKilledTotal() const
{
    int total = 0;
    for (int r = 0; r < NoOfRegions; r++)
        total += KilledCount[r];
    return total;
}


// WIN: all enemies killed, LOSS: all towers destroyed
GameStatus Battle::GetGameStatus() const
{
    if (GetKilledTotal() == TotalEnemies)
        return GAME_WIN;

    if (BCastle.AreAllTowersDestroyed())
        return GAME_LOSS;

    return GAME_DRAWN;
}


// total number of enemies loaded from the input file
int Battle::GetTotalEnemies() const
{
    return TotalEnemies;
}

// copy of the killed list; the caller can empty the copy
PriorityQueue<Enemy*> Battle::GetKilledEnemies() const
{
    return KilledEnemies;                        // without & after here (PriorityQueue<Enemy*>), c++ create copy 
}




// every active enemy acts on the tower of its region:
// fighter / berserker -> damage the tower, freezer -> throws ice,
// poisoner -> throws poison, healer -> heals a nearby enemy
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


// every tower fires (bullets / ice) at the highest-priority enemies of its own region
void Battle::TowersFire()
{
    for (int r = A_REG; r <= D_REG; ++r)
        BCastle.GetTower(static_cast<REGION>(r))->Fire(ActiveEnemies[r], TimeStep);
}


// move every enemy whose health reached zero from the active lists to the killed list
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

// SILENT MODE
// Does ONE complete time step of the battle (arrive, move, act, fire, collect
// killed enemies) and then moves the time forward by one.
// There is no drawing and no waiting for a mouse click, so main can call this
// function in a loop and finish the whole game very quickly.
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

// INTERACTIVE MODE
// Runs the whole battle with the GUI: after each time step the enemies are
// drawn, the status bar is printed, and the program waits for a mouse click
// before starting the next step.
// It is the same loop as RunSimulation(), but it does NOT ask for the input
// file name and does NOT load the file, because main and FileManager already
// did that before calling this function.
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
// called at the start of every time step:
// every tower takes the damage of the poison that is still active on it
void Battle::ApplyTowersPoison()
{
    for (int r = A_REG; r <= D_REG; ++r)
        BCastle.GetTower(static_cast<REGION>(r))->ApplyPoison();
}