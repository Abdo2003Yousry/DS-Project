#pragma once
#include "..\Defs.h"

class Enemy;

template <class T>
class LinkedList;

// Tower
// One of the 4 towers of the castle. A tower protects ONE region: it can only
// shoot the enemies of that region and only the enemies of that region attack it.
// It stores its health, power and N (the maximum number of enemies it can shoot
// per time step), its freeze state, the ice accumulated on it, the poison that is
// still active on it and the total damage it received (written in the output file).
// What a tower does:
//   * Fire        : chooses up to N enemies with the highest priority and shoots
//                   each one with a bullet or, at random times, with ice
//   * ReceiveXxx  : takes damage from fighters, ice from freezers and poison from
//                   poisoners (a frozen tower is only affected by fighters)
//   * Reconstruction (bonus): a tower with very low health shares health with the
//                   healthy towers (ReconstructTowers)
class Tower
{
private:
    REGION Region;			// region this tower protects
    double InitHealth; // initial health
    double Health;			// current health
    double Power;   		// TP from input file
    int MaxEnemies;			// Maximum number of enemies attacked per time step
    bool Frozen;			// True while the tower is frozen
    double IceAccumulated;	// Ice thrown on the tower 
    double IceThreshold;	//Freeze when IceAccumulated reaches it
    double TotalDamage;		// From fighters 
    int BulletShots;		// Number of bullet fires
    int IceShots;			// Number of ice fires
    int NextIceTime;        // time step when the next ice fire is allowed
    double PoisonSlots[PoisonDuration];   // PoisonSlots[i] = poison damage the tower takes i time steps from now
    /*bool DecideFireType();
    double CalcPriority(Enemy* e, int currentTime) const;
    int SelectTargets(LinkedList<Enemy*>& active, Enemy* targets[], int currentTime);*/

public:

    //// Initialization ////
    Tower();
    void SetData(REGION reg, double towerHealth, int numberEnemies, double towerPower);

    void SetRegion(REGION r);
    void SetMaxTargets(int n);
    void SetFirePower(double p);

    //// Getters & Setters ////
    void SetHealth(double h);
    double GetHealth() const;
    REGION GetRegion() const;
    double GetFirePower() const;
    int GetMaxTargets() const;
    double GetTotalDamage() const;
    bool IsDestroyed() const;
    bool IsFrozen() const;

    //// Attacks ////
    void ReceiveDamage(double d);
    void ReceiveIce(double ice);

    //// Freeze ////
    void UpdateFreezeState();
    //// Poison ////
    void ReceivePoison(double poisonPerStep);
    void ApplyPoison();
    bool IsPoisoned() const;

    //// Attacking ////
    void Fire(LinkedList<Enemy*>& active, int currentTime);
    void FireBullet(Enemy* e, int currentTime);
    void FireIce(Enemy* e, int currentTime);
    // add missing fun by abdelrhman
    // Fire
    bool DecideFireType(int currentTime);
    double CalcPriority(Enemy* e, int currentTime) const;
    int SelectTargets(LinkedList<Enemy*>& active, Enemy* targets[], int currentTime);

    //// Reconstruction (Bonus) ////
    // A tower whose health is below 20% of its initial health is "low".
    // A low tower asks the healthy towers for help: the low tower and the healthy
    // towers put their health together and share it equally.
    static const double LOW_HEALTH_PERCENT;     // 0.20  (= 20%)

    bool IsLowHealth() const;                   // alive, but below 20% of its initial health
    bool CanDonateHealth() const;               // alive and NOT low -> allowed to share its health

    // Checks all the towers and reconstructs every low tower (see Tower.cpp)
    static void ReconstructTowers(Tower* towers[], int count);
};