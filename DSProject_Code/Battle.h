
#pragma once

#include "Enemies/Enemy.h"
#include "Castle/Castle.h"

#include "Data_structure/LinkedQueue.h"
#include "Data_structure/LinkedList.h"
#include "Data_structure/PriorityQueue.h"

class GUI;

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
<<<<<<< HEAD
=======

>>>>>>> b465bb0c7569547a1c0e1fb6404e3c6885b78219
    void RefreshDrawingArray();
    void PrintStatus(GUI* pGUI) const;
    void ClearAllEnemies();


    void KillEnemy(Enemy* e);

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
<<<<<<< HEAD
    int GetTotalEnemies() const;
    PriorityQueue<Enemy*> GetKilledEnemies() const;
    
};
=======

};
>>>>>>> b465bb0c7569547a1c0e1fb6404e3c6885b78219
