#pragma once

#include "Tower.h"

// Castle owns one tower for each region and exposes tower state to Battle.
class Castle
{
private:
    Tower Towers[NoOfRegions];

    // Return the next region clockwise, whether or not its tower is alive.
    REGION GetNextRegion(REGION r) const;

public:
    Castle();

    void SetTowersData(double TH, int N, double TP);
    Tower* GetTower(REGION r);
    double GetTowerHealth(REGION r) const;
    bool IsTowerDestroyed(REGION r) const;
    bool AreAllTowersDestroyed() const;
    int GetNumberOfAliveTowers() const;
    REGION GetNextAliveRegion(REGION r) const;
    double GetTotalDamage(REGION r) const;
};
