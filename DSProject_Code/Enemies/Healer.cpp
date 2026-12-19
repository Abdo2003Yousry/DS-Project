#include "Healer.h"

#include "Healer.h"

Healer::Healer(color r_c, REGION r_region, int r_id,
    int r_arrivalTime, double r_health, double r_power,
    int r_reloadPeriod, int d)
    : Enemy(r_c, r_region, r_id, r_arrivalTime,
        r_health, r_power, r_reloadPeriod, Healer_Type, d)
{
}



#include <cstdlib>

void Healer::Act(Tower* tower, Enemy* enemies[], int count, int currentTime) 
{
    if (GetState() != Active || !CanAct(currentTime))
        return;

    for (int i = 0; i < count; i++)
    {
        if (enemies[i] == this)
            continue;

        int distanceDifference = abs(enemies[i]->GetDistance() - GetDistance());

        if (distanceDifference > 2 ||
            enemies[i]->GetHealth() == enemies[i]->GetOriginalHealth())
            continue;

        enemies[i]->Heal(GetPower() / 2.0); // decided by Trial and Error

        UpdateNextActionTime(currentTime);

        break;
    }
       
}

