#include "Fighter.h"

#include "../Castle/Tower.h"

// Constructor: passes all the data to the Enemy base class and sets the enemy
// type to Fighter_Type.
Fighter::Fighter(color r_c, REGION r_region, int r_id,
    int r_arrivalTime, double r_health, double r_power,
    int r_reloadPeriod, int d)
    : Enemy(r_c, r_region, r_id, r_arrivalTime,
        r_health, r_power, r_reloadPeriod, Fighter_Type, d)
{}

// Act: the fighter attacks the tower. It only acts if it is Active and its reload
// period has finished (CanAct). Steps:
//   1) K = 1, or K = 0.5 if the health is less than half of the original health
//   2) damage = (K * power) / distance      (formula of the project document)
//   3) the damage is sent to the tower (Tower::ReceiveDamage)
//   4) the action time is updated, so the fighter waits its reload period
// The enemies array and count are not used by the fighter.
void Fighter::Act(Tower* tower, Enemy* enemies[], int count, int currentTime)
{
    if (GetState() == Active && CanAct(currentTime))
    {
        double K = 1; // k =1 if enemy health >= original health otherwose k=0.5

        if (GetHealth() < GetOriginalHealth() / 2)
            K = 0.5;

        double damage = (K * GetPower()) / GetDistance(); // given formula by pdf

        // Send damage to tower
        tower->ReceiveDamage(damage);

        UpdateNextActionTime(currentTime);
    }
}





