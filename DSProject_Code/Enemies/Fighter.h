#pragma once

#include "..\Defs.h"
#include "..\CMUgraphicsLib\CMUgraphics.h"

#include "Enemy.h"


// Fighter  (enemy type 1)
// Attacks the tower of its region and causes damage to it. Its damage
// = (K / distance) * power, where K = 1 for a healthy fighter and K = 0.5 when
// its health is less than half of its original health.
class Fighter : public Enemy {
public:
    Fighter(color r_c, REGION r_region, int r_id,
        int r_arrivalTime, double r_health, double r_power,
        int r_reloadPeriod, int d = MaxDistance);

    // Attack the tower
    void Act(Tower* tower, Enemy* enemies[],
        int count, int currentTime) override;
};