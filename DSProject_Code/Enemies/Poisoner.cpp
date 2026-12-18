#include "Poisoner.h"
#include "../Castle/Tower.h"

Poisoner::Poisoner(color r_c, REGION r_region, int r_id,
    int r_arrivalTime, double r_health, double r_power,
    int r_reloadPeriod, int d)
    : Enemy(r_c, r_region, r_id, r_arrivalTime,
        r_health, r_power, r_reloadPeriod, Poisoner_Type, d)
{
}

// The poison damage per step is a fraction of what a fighter would do in one hit:
// poison per step = (Power / Distance) / PoisonDamageDivisor
// The tower applies it for PoisonDuration time steps and stacks it with older poison
void Poisoner::Act(Tower* tower, Enemy* enemies[], int count, int currentTime)
{
    if (GetState() == Active && CanAct(currentTime))
    {
        double K = 1; // k =1 if enemy health >= original health otherwose k=0.5

        if (GetHealth() < GetOriginalHealth() / 2)
            K = 0.5;
        double poisonPerStep = ((K *GetPower()) / GetDistance()) / PoisonDamageDivisor;

        tower->ReceivePoison(poisonPerStep);

        UpdateNextActionTime(currentTime);
    }
}