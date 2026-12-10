#pragma once

#include "..\Defs.h"
#include "..\CMUgraphicsLib\CMUgraphics.h"

#include "Enemy.h"


// Healer  (enemy type 2)
// Does not attack the tower. It heals other enemies of its region that are at
// most 2 meters away from it (forward or backward). It can not heal killed
// enemies. Healers must not be more than 20% of all the enemies (checked while
// the input file is loaded). A tower bullet damages a healer less (K = 2).
class Healer : public Enemy {
public:
    Healer(color r_c, REGION r_region, int r_id,
        int r_arrivalTime, double r_health, double r_power,
        int r_reloadPeriod, int d = MaxDistance);

    // Heal nearby enemies
    void Act(Tower* tower, Enemy* enemies[],
        int count, int currentTime) override;
};