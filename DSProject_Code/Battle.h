#pragma once


#include "Enemies/Enemy.h"
#include "Castle/Castle.h"
#include "Data_structure/LinkedQueue.h"
#include "Data_structure/LinkedList.h"

class GUI;

class Battle
{
private:
    Castle BCastle;

    // The input is sorted by arrival time, so this queue is efficient:
    // enqueue/dequeue/peek are O(1).
    struct InactiveEnemyRecord
    {
        Enemy* Ptr;
        int ArrivalTime;
        InactiveEnemyRecord() : Ptr(0), ArrivalTime(0) {}
        InactiveEnemyRecord(Enemy* enemy, int arrival)
            : Ptr(enemy), ArrivalTime(arrival) {}
    };

    LinkedQueue<InactiveEnemyRecord> InactiveEnemies;
    LinkedList<Enemy*> ActiveEnemies[NoOfRegions];

    // The GUI drawing interface requires one array containing all active enemies.
    Enemy* BEnemiesForDraw[MaxEnemyCount];
    int EnemyCount;

    int TotalEnemies;
    int KilledEnemies[NoOfRegions];
    int TimeStep;

    void MoveArrivedEnemies();
    int GetActiveCount() const;
<<<<<<< Updated upstream
    void KillRandomActiveEnemies(int maximumToKill);
=======
    int CountActiveOfType(REGION region, enemyType type) const;

>>>>>>> Stashed changes
    void RefreshDrawingArray();
    void PrintStatus(GUI* pGUI) const;
    void ClearAllEnemies();

<<<<<<< Updated upstream
=======

    void KillEnemy(Enemy* e);

>>>>>>> Stashed changes
public:
    Battle();
    ~Battle();

    bool AddInactiveEnemy(Enemy* Ptr, int arrivalTime = 0);
    void AddEnemy(Enemy* Ptr);
    void SetTowersData(double health, int maxEnemies, int towerPower);

    Castle* GetCastle();
    void RunSimulation();
<<<<<<< Updated upstream
};
=======

    // ---- Phase 2 : the two run modes (used by main) ----
    void StepOnce();          // one full time step, NO GUI (silent mode)
    void RunInteractive();    // run the whole battle with the GUI (interactive mode)

    // Person A
    void UpdateTowersFreeze();
    void MoveEnemies();
    void EnemiesAct();
    void TowersFire();
    void CollectKilledEnemies();
    void RunStep();

    // Person B
    void TransportEnemies();
    bool IsGameOver() const;
    GameStatus GetGameStatus() const;
    int GetKilledTotal() const;

};
>>>>>>> Stashed changes
