#include "Battle.h"
#include "FileManager.h"
#include "GUI/GUI.h"

#include <iostream>
#include <cstdlib>
#include <ctime>
#include <sstream>

Battle::Battle() : EnemyCount(0), TotalEnemies(0), TimeStep(0)
{
    for (int i = 0; i < NoOfRegions; ++i)
        KilledEnemies[i] = 0;
    for (int j = 0; j < MaxEnemyCount; ++j)
        BEnemiesForDraw[j] = 0;
}

Battle::~Battle()
{
    ClearAllEnemies();
}

void Battle::ClearAllEnemies()
{
    InactiveEnemyRecord record;
    while (InactiveEnemies.dequeue(record))
        delete record.Ptr;

    for (int region = A_REG; region <= D_REG; ++region)
    {
        Enemy* enemy = 0;
        while (ActiveEnemies[region].removeFirst(enemy))
            delete enemy;
    }
    EnemyCount = 0;
}

bool Battle::AddInactiveEnemy(Enemy* Ptr, int arrivalTime)
{
    if (Ptr == 0 || arrivalTime < 0 || TotalEnemies >= MaxEnemyCount)
        return false;

    InactiveEnemies.enqueue(InactiveEnemyRecord(Ptr, arrivalTime));
    ++TotalEnemies;
    return true;
}

void Battle::AddEnemy(Enemy* Ptr)
{
    if (Ptr != 0)
        AddInactiveEnemy(Ptr, Ptr->GetArrivalTime());
}

void Battle::SetTowersData(double health, int maxEnemies, int towerPower)
{
    BCastle.SetTowersData(maxEnemies, towerPower);
    for (int region = A_REG; region <= D_REG; ++region)
        BCastle.SetTowerHealth(static_cast<REGION>(region), health);
}

Castle* Battle::GetCastle()
{
    return &BCastle;
}

void Battle::MoveArrivedEnemies()
{
    InactiveEnemyRecord record;
    while (InactiveEnemies.peek(record) && record.ArrivalTime <= TimeStep)
    {
        InactiveEnemies.dequeue(record);
        Enemy* enemy = record.Ptr;
        REGION region = enemy->GetRegion();

        // Keep the GUI's vertical stack within its supported 15 slots.
        int distance = MaxDistance;
        for (; distance >= MinDistance; --distance)
        {
            int atDistance = 0;
            Node<Enemy*>* current = ActiveEnemies[region].getHead();
            while (current != 0)
            {
                if (current->getItem()->GetDistance() == distance)
                    ++atDistance;
                current = current->getNext();
            }
            if (atDistance < MaxVerticalEnemies)
                break;
        }
        if (distance < MinDistance)
            distance = MinDistance;

        enemy->SetDistance(distance);
        enemy->SetState(Active);
        ActiveEnemies[region].insertEnd(enemy);
    }
}

int Battle::GetActiveCount() const
{
    int total = 0;
    for (int region = A_REG; region <= D_REG; ++region)
        total += ActiveEnemies[region].getCount();
    return total;
}

void Battle::KillRandomActiveEnemies(int maximumToKill)
{
    for (int killed = 0; killed < maximumToKill; ++killed)
    {
        Enemy* candidates[MaxEnemyCount];
        int candidateCount = 0;

        for (int region = A_REG; region <= D_REG; ++region)
        {
            Node<Enemy*>* current = ActiveEnemies[region].getHead();
            while (current != 0 && candidateCount < MaxEnemyCount)
            {
                candidates[candidateCount++] = current->getItem();
                current = current->getNext();
            }
        }

        if (candidateCount == 0)
            return;

        Enemy* selected = candidates[std::rand() % candidateCount];
        REGION region = selected->GetRegion();
        if (ActiveEnemies[region].remove(selected))
        {
            selected->SetState(Killed);
            ++KilledEnemies[region];
            delete selected;
        }
    }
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

void Battle::PrintStatus(GUI* pGUI) const
{
    std::ostringstream status;
    status << "Step: " << TimeStep;
    for (int region = A_REG; region <= D_REG; ++region)
    {
        status << " | " << static_cast<char>('A' + region)
            << " HP: " << BCastle.GetTowerHealth(static_cast<REGION>(region));
    }
    // Add each region's active and killed counts, as required by Phase 1.
    for (int region = A_REG; region <= D_REG; ++region)
    {
        status << " | " << static_cast<char>('A' + region)
            << " Active: " << ActiveEnemies[region].getCount()
            << " Killed: " << KilledEnemies[region];
    }
    status << " | Click to advance";
    pGUI->PrintMessage(status.str());
}

void Battle::RunSimulation()
{
    std::cout << "===== Castle Battle - Phase 1 =====\n";
    std::cout << "Enter input file name (example: input.txt): ";
    std::string filename;
    std::cin >> filename;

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
    while (!InactiveEnemies.isEmpty() || GetActiveCount() > 0)
    {
        MoveArrivedEnemies();
        RefreshDrawingArray();
        pGUI->DrawBattle(BEnemiesForDraw, EnemyCount);
        PrintStatus(pGUI);

        pGUI->GetPointClicked(click);
        KillRandomActiveEnemies(4);
        ++TimeStep;
    }

    RefreshDrawingArray();
    pGUI->DrawBattle(BEnemiesForDraw, EnemyCount);
    std::ostringstream finalStatus;
    int totalKilled = 0;
    for (int region = A_REG; region <= D_REG; ++region)
        totalKilled += KilledEnemies[region];

    finalStatus << "Phase 1 complete | Total: " << TotalEnemies
        << " | Killed: " << totalKilled;
    pGUI->PrintMessage(finalStatus.str());
    std::cout << "Phase 1 completed. Time steps: " << TimeStep << "\n";

    delete pGUI;
}
<<<<<<< Updated upstream
=======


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
>>>>>>> Stashed changes
