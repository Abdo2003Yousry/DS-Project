#include "Berserker.h"
#include "../Castle/Tower.h"

Berserker::Berserker(color r_c, REGION r_region, int r_id,
    int r_arrivalTime, double r_health, double r_power,
    int r_reloadPeriod, int d)
    : Enemy(r_c, r_region, r_id, r_arrivalTime,
        r_health, r_power, r_reloadPeriod, Berserker_Type, d)
{
}

// rage = 1 when healthy, up to BerserkerMaxRage when almost dead
// damage = (rage * Power) / Distance
void Berserker::Act(Tower* tower, Enemy* enemies[], int count, int currentTime)
{
    if (GetState() == Active && CanAct(currentTime))
    {
        // how much of its health is lost (0 = none, close to 1 = almost dead)
        double lostRatio = 1 - GetHealth() / GetOriginalHealth();

        double rage = 1 + lostRatio * (BerserkerMaxRage - 1);
        double K = 1; // k =1 if enemy health >= original health otherwose k=0.5

        if (GetHealth() < GetOriginalHealth() / 2)
            K = 0.5;
        double damage = (rage * K *GetPower()) / GetDistance();

        tower->ReceiveDamage(damage);

        UpdateNextActionTime(currentTime);
    }
}