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
            << ") | Killed: " << KilledCount[region];
        lines[region + 1] = line.str();
    }

    pGUI->PrintStatusLines(lines, NoOfRegions + 1);
}
void Battle::RunSimulation()
{
    std::cout << "===== Castle Battle - Phase 1 =====\n";
    std::cout << "Enter input file name (example: input.txt): ";
    std::string filename;
    std::getline(std::cin >> std::ws, filename);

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

    std::srand(static_cast<unsigned int>(std::time(0)));
    GUI* pGUI = new GUI;
    Point click;

    pGUI->PrintMessage("Phase 1 ready. Click to start.");
    pGUI->GetPointClicked(click);

    // Time starts at zero so enemies whose arrival time is zero are handled.
 // TEMP condition until IsGameOver() is written (Person B)
    while ((!InactiveEnemies.isEmpty() || GetActiveCount() > 0)
        && !BCastle.AreAllTowersDestroyed())
    {
        RunStep();                       // arrive + move + act + fire + collect killed
        RefreshDrawingArray();
        pGUI->DrawBattle(BEnemiesForDraw, EnemyCount);
        PrintStatus(pGUI);

        pGUI->GetPointClicked(click);    // wait for a click, then go to the next step
        ++TimeStep;
    }

    RefreshDrawingArray();
    pGUI->DrawBattle(BEnemiesForDraw, EnemyCount);
    std::ostringstream finalStatus;
    int totalKilled = 0;
    for (int region = A_REG; region <= D_REG; ++region)
        totalKilled += KilledCount[region];

    finalStatus << "Phase 1 complete | Total: " << TotalEnemies
        << " | Killed: " << totalKilled;
    pGUI->PrintMessage(finalStatus.str());
    std::cout << "Phase 1 completed. Time steps: " << TimeStep << "\n";

    delete pGUI;
}


// move enemies whose arrival time came from Inactive to Active
void Battle::MoveArrivedEnemies()
{
    Enemy* e;

    // peek first, so we do not remove an enemy that did not arrive
    while (InactiveEnemies.peek(e) && e->GetArrivalTime() <= TimeStep)
    {
        InactiveEnemies.dequeue(e);

        e->SetState(Active);                    // now it is active
        ActiveEnemies[e->GetRegion()].insertEnd(e);   // list of its region
    }
}




// move one active enemy from its region list to the killed list
void Battle::KillEnemy(Enemy* e)
{
    ActiveEnemies[e->GetRegion()].remove(e);   // remove from active list

    e->SetState(Killed);
    e->SetKilledTime(TimeStep);

    // smallest kill time leaves first 
   // smallest kill time leaves first, ties broken by the smallest first-shot delay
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


// every active enemy acts on the tower of its region:
// fighter -> damages the tower, freezer -> throws ice, healer -> heals a nearby enemy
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


// one complete time step of the battle
void Battle::RunStep()
{
    UpdateTowersFreeze();      // 1. towers frozen in the previous step are released
    MoveEnemies();             // 2. old active enemies move
    MoveArrivedEnemies();      // 3. new enemies arrive at distance 60 (they do not move on arrival)
    EnemiesAct();              // 4. enemies attack / freeze / heal
    TowersFire();              // 5. towers fire
    CollectKilledEnemies();    // 6. dead enemies go to the killed list
    // TransportEnemies();     // 7. Person B's function: uncomment after it is written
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
    RunStep();      // everything that happens inside one time step
    ++TimeStep;     // now go to the next time step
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
        RunStep();                              // one complete time step
        RefreshDrawingArray();                  // update the pointers used for drawing
        pGUI->DrawBattle(BEnemiesForDraw, EnemyCount);   // draw the enemies
        PrintStatus(pGUI);                      // print the status bar

        pGUI->GetPointClicked(click);           // wait for a click, then next step
        ++TimeStep;
    }

    // the battle is over: draw the last state and tell the user
    RefreshDrawingArray();
    pGUI->DrawBattle(BEnemiesForDraw, EnemyCount);
    pGUI->PrintMessage("Battle finished. Click to close the window.");
    pGUI->GetPointClicked(click);

    delete pGUI;     // closes the window
}