#include "Poisoner.h"
#include "../Castle/Tower.h"

// Constructor: passes all the data to the Enemy base class and sets the enemy
// type to Poisoner_Type.
Poisoner::Poisoner(color r_c, REGION r_region, int r_id,
    int r_arrivalTime, double r_health, double r_power,
    int r_reloadPeriod, int d)
    : Enemy(r_c, r_region, r_id, r_arrivalTime,
        r_health, r_power, r_reloadPeriod, Poisoner_Type, d)
{}

// Act: the poisoner throws poison on the tower. It only acts if it is Active and
// its reload period has finished (CanAct).
//     poison per step = (power / distance) / PoisonDamageDivisor
// which is a fraction of what a fighter would do in one hit. The tower applies it
// for PoisonDuration time steps and adds it to any older poison that is still
// active (stacking); a frozen tower ignores poison. Then the action time is
// updated to start the reload period.
void Poisoner::Act(Tower* tower, Enemy* enemies[], int count, int currentTime)
{
    if (GetState() == Active && CanAct(currentTime))
    {
        double poisonPerStep = (GetPower() / GetDistance()) / PoisonDamageDivisor;

        tower->ReceivePoison(poisonPerStep);

        UpdateNextActionTime(currentTime);
    }
}