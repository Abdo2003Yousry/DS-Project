#include "Freezer.h"
#include "../Castle/Tower.h"
// Constructor: passes all the data to the Enemy base class and sets the enemy
// type to Freezer_Type.
Freezer::Freezer(color r_c, REGION r_region, int r_id,
    int r_arrivalTime, double r_health, double r_power,
    int r_reloadPeriod, int d)
    : Enemy(r_c, r_region, r_id, r_arrivalTime,
        r_health, r_power, r_reloadPeriod, Freezer_Type, d)
{}

// Act: the freezer throws ice on the tower. It only acts if it is Active and its
// reload period has finished (CanAct). The amount of ice is
//     iceAmount = power / distance
// (so a closer and stronger freezer throws more ice). The amount is sent to the
// tower (Tower::ReceiveIce), which accumulates it, limits a single shot and
// freezes itself when the threshold is reached (a tower that is already frozen
// ignores the ice). Then the action time is updated to start the reload period.
void Freezer::Act(Tower* tower, Enemy* enemies[], int count, int currentTime)
{
    if (GetState() == Active && CanAct(currentTime))
    {
        double iceAmount = GetPower() / GetDistance(); //decided by trial and error // Çáßãíå åÊÚÊãÌ Úáì ãÓÇÝÊå ãä ÇáÈÑÌ æßãÇä åæ ÞæÊå ßÇã 

        // Send ice amount and freeze duration to tower
        tower->ReceiveIce(iceAmount);

        UpdateNextActionTime(currentTime);
    }
}