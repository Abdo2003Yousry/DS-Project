#pragma once

#include "..\Defs.h"
#include "..\CMUgraphicsLib\CMUgraphics.h"

#include "Enemy.h"


// Freezer  (enemy type 3)
// Throws ice on the tower of its region. The ice accumulates on the tower and
// when it reaches the tower's freezing threshold the tower is frozen for one time
// step (a frozen tower can not shoot). A single ice shot can never reach the
// threshold by itself (the tower limits every ice shot).
class Freezer : public Enemy {
public:
    Freezer(color r_c, REGION r_region, int r_id,
        int r_arrivalTime, double r_health, double r_power,
        int r_reloadPeriod, int d = MaxDistance);

    // Freeze the tower
    void Act(Tower* tower, Enemy* enemies[],
        int count, int currentTime) override;
};