#include "Leech.h"
#include "../Castle/Tower.h"

Leech::Leech(color r_c, REGION r_region, int r_id,
    int r_arrivalTime, double r_health, double r_power,
    int r_reloadPeriod, int d)
    : Enemy(r_c, r_region, r_id, r_arrivalTime,
        r_health, r_power, r_reloadPeriod, Leech_Type, d)
{
}

// damage = Power / Distance (like a fighter with K = 1)
// the leech heals by a part of the damage the tower REALLY lost
// (ReceiveDamage cuts the damage to the remaining health of the tower)
void Leech::Act(Tower* tower, Enemy* enemies[], int count, int currentTime)
{
    if (GetState() == Active && !IsFrozen(currentTime) && CanAct(currentTime))
    {
        double K = 1; // k =1 if enemy health >= original health otherwose k=0.5

        if (GetHealth() < GetOriginalHealth() / 2)
            K = 0.5;

        double damage = (K * GetPower()) / GetDistance(); // given formula by pdf

        double healthBefore = tower->GetHealth();
        tower->ReceiveDamage(damage); 
        double lost = healthBefore - tower->GetHealth();   // real loss

        Heal(lost * LeechRatio);       // Heal never passes OriginalHealth

        UpdateNextActionTime(currentTime);
    }
}