
#pragma once

#include "Enemies/Enemy.h"
#include "Castle/Castle.h"

#include "Data_structure/LinkedQueue.h"
#include "Data_structure/LinkedList.h"
#include "Data_structure/PriorityQueue.h"

class GUI;

// Battle  (the controller of the game)
// Connects all the other classes and runs the simulation time step by time step.
// It owns the castle and ALL the enemies, and stores them in these lists:
//   * InactiveEnemies : LinkedQueue, enemies that have not arrived yet. The input
//                       file is sorted by arrival time, so a FIFO queue is enough.
//   * ActiveEnemies   : one LinkedList for each region, so a tower only walks over
//                       the enemies of its own region.
//   * KilledEnemies   : PriorityQueue ordered by kill time (then by FD).
// One time step: release frozen towers, apply poison, move enemies, activate
// arrived enemies, transport enemies of destroyed towers, enemies act, towers
// fire, collect the killed enemies, reconstruct low towers.
// It supports two run modes: RunInteractive (GUI, click for each step) and
// StepOnce (silent mode, called in a loop by main).
// Battle deletes all the enemies in its destructor (every enemy is allocated once
// and only pointers are moved between the lists).
class Battle
{
private:
    Castle BCastle;

    // 1. Enemies that have not arrived yet
    LinkedQueue<Enemy*> InactiveEnemies;

    // 2. Active enemies: one LinkedList for each region
    LinkedList<Enemy*> ActiveEnemies[NoOfRegions];

    // 3. Killed enemies, sorted by priority
    PriorityQueue<Enemy*> KilledEnemies;

    // GUI drawing array
    Enemy* BEnemiesForDraw[MaxEnemyCount];
    int EnemyCount;

    // Simulation information
    int TotalEnemies;
    int KilledCount[NoOfRegions];
    int TimeStep;

    // Helper functions
    void MoveArrivedEnemies();
    int GetActiveCount() const;
    int CountActiveOfType(REGION region, enemyType type) const;

    void RefreshDrawingArray();
    void PrintStatus(GUI* pGUI) const;
    void ClearAllEnemies();


    void KillEnemy(Enemy* e);
    void ApplyTowersPoison();

public:
    Battle();
    ~Battle();

    bool AddInactiveEnemy(Enemy* Ptr, int arrivalTime = 0);
    void AddEnemy(Enemy* Ptr);

    void SetTowersData(double health, int maxEnemies, double towerPower);

    Castle* GetCastle();

    void RunSimulation();

    // ---- Phase 2 : the two run modes (used by main) ----
    void StepOnce();          // one full time step, NO GUI (silent mode)
    void RunInteractive();    // run the whole battle with the GUI (interactive mode)

    // Person A
    void UpdateTowersFreeze();
    void MoveEnemies();
    void EnemiesAct();
    void TowersFire();
    void CollectKilledEnemies();
    void RunStep(GUI* pGUI);

    // Person B
    void TransportEnemies();
    bool IsGameOver() const;
    GameStatus GetGameStatus() const;
    int GetKilledTotal() const;

    int GetTotalEnemies() const;
    PriorityQueue<Enemy*> GetKilledEnemies() const;

};
