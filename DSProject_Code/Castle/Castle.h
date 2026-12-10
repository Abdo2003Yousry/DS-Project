#include "Castle.h"

#include "..\GUI\GUI.h"

// Constructor: gives each of the 4 towers its region (tower 0 = A, 1 = B, 2 = C,
// 3 = D). The real data (health, N, power) arrives later in SetTowersData.
Castle::Castle()
{
	for (int i = 0; i < NoOfRegions; i++)
		Towers[i].SetRegion((REGION)i);
}


// SetTowersData: gives all four towers the data read from the first line of the
// input file: TH = starting health, N = maximum number of enemies a tower can
// attack per time step, TP = tower power. Every tower gets the same values.
void Castle::SetTowersData(double TH, int N, double TP)
{
	for (int i = 0; i < NoOfRegions; i++)
	{
		Towers[i].SetData((REGION)i, TH, N, TP);
	}
}

// GetTower: returns a pointer to the tower that protects region r, so the caller
// can make it fire, freeze, receive damage, etc.
Tower* Castle::GetTower(REGION r)
{
	return &Towers[r];
}

// GetTowerHealth: returns the current health of the tower of region r (shown in
// the status bar and inside the castle in the GUI).
double Castle::GetTowerHealth(REGION r) const
{
	return Towers[r].GetHealth();
}

// IsTowerDestroyed: returns true if the tower of region r has no health left
// (health <= 0). Its enemies must then be transported to the next region.
bool Castle::IsTowerDestroyed(REGION r) const
{
	return Towers[r].IsDestroyed();   // Health <= 0
}


// AreAllTowersDestroyed: returns true when no tower is alive. This is the LOSS
// condition of the game and one of the conditions that stop the simulation.
bool Castle::AreAllTowersDestroyed() const
{
	return GetNumberOfAliveTowers() == 0;
}



// GetNumberOfAliveTowers: counts and returns how many of the 4 towers still have
// health (a value from 0 to 4).
int Castle::GetNumberOfAliveTowers() const
{
	int count = 0;   // number of alive towers

	for (int i = 0; i < NoOfRegions; i++)
		if (!Towers[i].IsDestroyed())   // tower is still alive
			count++;

	return count;
}


// GetNextRegion (private): returns the region that comes after r clockwise
// (A -> B -> C -> D -> A), even if the tower of that region is destroyed.
REGION Castle::GetNextRegion(REGION r) const
{
	return (REGION)((r + 1) % NoOfRegions);
}

// GetNextAliveRegion: returns the first region after r (clockwise A -> B -> C ->
// D -> A) whose tower is still alive; destroyed towers are skipped. If every
// tower is destroyed it returns r itself. Used to decide where the enemies go
// when the tower of their region is destroyed.
REGION Castle::GetNextAliveRegion(REGION r) const
{
	REGION next = GetNextRegion(r);

	for (int i = 0; i < NoOfRegions; i++)
	{
		if (!Towers[next].IsDestroyed())
			return next;
		else
			next = GetNextRegion(next);
	}

	return r;  //no alive tower
}

// GetTotalDamage: returns the total damage the enemies caused to the tower of
// region r from the beginning of the simulation (written in the output file).
double Castle::GetTotalDamage(REGION r) const
{
	return Towers[r].GetTotalDamage();
}


