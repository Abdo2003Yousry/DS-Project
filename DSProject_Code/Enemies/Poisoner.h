#pragma once

#include "..\Defs.h"
#include "..\CMUgraphicsLib\CMUgraphics.h"

#include "Enemy.h"

class Poisoner : public Enemy {
public:
    Poisoner(color r_c, REGION r_region, int r_id,
        int r_arrivalTime, double r_health, double r_power,
        int r_reloadPeriod, int d = MaxDistance);

    // Throw poison on the tower
    void Act(Tower* tower, Enemy* enemies[],
        int count, int currentTime) override;
};