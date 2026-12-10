#pragma once

#include "..\Defs.h"
#include "..\CMUgraphicsLib\CMUgraphics.h"

#include "Enemy.h"

// Poisoner  (enemy type 4, extra enemy type of the bonus)
// Throws poison on the tower of its region. The poison keeps damaging the tower
// at the start of each of the following PoisonDuration time steps, and the poison
// of several poisoners stacks. It is weaker per step than a fighter hit, and the
// total poison damage per step is limited by the tower.
class Poisoner : public Enemy {
public:
    Poisoner(color r_c, REGION r_region, int r_id,
        int r_arrivalTime, double r_health, double r_power,
        int r_reloadPeriod, int d = MaxDistance);

    // Throw poison on the tower
    void Act(Tower* tower, Enemy* enemies[],
        int count, int currentTime) override;
};