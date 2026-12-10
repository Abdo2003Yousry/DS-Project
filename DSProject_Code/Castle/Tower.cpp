#include "Tower.h"
#include "..\Enemies\Enemy.h"
#include "..\Data_structure\LinkedList.h"
#include "..\Data_structure\PriorityQueue.h"
#include <cstdlib>
#include <cmath>

//// Initialization ////

// Constructor: sets every attribute to a safe default (health, power and N are
// zero, not frozen, no ice, no poison, no shots fired yet, region A) until the
// real data arrives from the input file through SetData.
Tower::Tower()
{
    Region = A_REG;			    // region this tower protects
    InitHealth = 0;		        // initial health
    Health = 0;				    // current health
    Power = 0;	    		    // TP from input file
    MaxEnemies = 0;				// Maximum number of enemies attacked per time step
    Frozen = false;			    // True while the tower is frozen
    IceAccumulated = 0;		    // Ice thrown on the tower 
    IceThreshold = 0;		    //Freeze when IceAccumulated reaches it
    TotalDamage = 0;			// From fighters 
    BulletShots = 0;			// Number of bullet fires
    IceShots = 0;				// Number of ice fires
    NextIceTime = 0;
    for (int i = 0; i < PoisonDuration; i++)
        PoisonSlots[i] = 0;
    SetHealth(InitHealth);
}

// SetData: stores the data of the input file in the tower. Called for every tower
// by Castle::SetTowersData.
//   region = the region the tower protects      TH = starting health
//   N      = max enemies shot per time step      TP = tower power
// The current health is set to TH, and the freezing threshold is set to 10% of the
// initial health: the tower freezes when the accumulated ice reaches it.
void Tower::SetData(REGION region, double TH, int N, double TP)
{
    Region = region;
    MaxEnemies = N;
    Power = TP;
    InitHealth = TH;
    SetHealth(TH);
    IceThreshold = 0.1 * TH;
    //freeze limit = 10% of initial health
    //tower freezes when accumulated ice reaches 10% of its initial health
}

//// Getters & Setters ////

// SetRegion: changes the region that this tower protects.
void Tower::SetRegion(REGION r)
{
    Region = r;
}

// SetMaxTargets: changes N, the maximum number of enemies the tower can shoot in
// one time step.
void Tower::SetMaxTargets(int n)
{
    MaxEnemies = n;
}

// SetFirePower: changes the tower power (TP) used in the bullet damage formula.
void Tower::SetFirePower(double p)
{
    Power = p;
}

//////////////////////////////////

// SetHealth: sets the current health to h. A value of zero or less becomes 0
// (the tower is destroyed), so the health is never negative.
void Tower::SetHealth(double h)
{
    if (h > 0)
        Health = h;
    else
        Health = 0;
}

// GetHealth: returns the current health of the tower (shown by the status bar
// and inside the castle in the GUI).
double Tower::GetHealth() const
{
    return Health;
}

// GetRegion: returns the region (A, B, C or D) that this tower protects.
REGION Tower::GetRegion() const
{
    return Region;
}

// GetFirePower: returns the tower power TP.
double Tower::GetFirePower() const
{
    return Power;
}

// GetMaxTargets: returns N, the maximum number of enemies the tower can shoot in
// one time step.
int Tower::GetMaxTargets() const
{
    return MaxEnemies;
}

// GetTotalDamage: returns the total damage this tower received from the enemies
// (fighters and poison) from the beginning. It is written in the output file.
double Tower::GetTotalDamage() const
{
    return TotalDamage;
}

// IsDestroyed: returns true when the health is zero or less. A destroyed tower
// does not shoot, and its enemies are transported to the next alive region.
bool Tower::IsDestroyed() const
{
    return Health <= 0;
}

// IsFrozen: returns true while the tower is frozen. A frozen tower can not shoot.
bool Tower::IsFrozen() const
{
    return Frozen;
}


//// Attacks ////

// ReceiveDamage: the tower takes damage d from an enemy (called by the fighter,
// with d = (K / distance) * power, and by ApplyPoison). The damage is limited to
// the remaining health, so the health never becomes negative. The damage that was
// really taken is added to TotalDamage (used in the output file).
void Tower::ReceiveDamage(double d)
{
    if (d > Health)     d = Health;   // damage cannot exceed the remaining health
    SetHealth(Health - d);
    TotalDamage += d;
}

// ReceiveIce: the tower receives an amount of ice from a Freezer.
//   * If the tower is already frozen the ice has no effect.
//   * One ice shot is limited to half of the freezing threshold, so the threshold
//     can never be reached by a single shot.
//   * The ice is added to IceAccumulated. When it reaches the threshold the tower
//     becomes frozen and the accumulated ice starts again from zero.
void Tower::ReceiveIce(double ice)
{
    if (Frozen)     return;

    //the freezing threshold of a tower can never be reached by a single ice shot
    if (ice > 0.5 * IceThreshold)
    {
        ice = 0.5 * IceThreshold;
    }

    IceAccumulated += ice;
    if (IceAccumulated >= IceThreshold)
    {
        Frozen = true;
        IceAccumulated = 0;
    }
}

//// Freeze ////

// UpdateFreezeState: called by Battle at the start of every time step. It
// releases the tower, because a freeze lasts only one time step.
void Tower::UpdateFreezeState()
{
    Frozen = false;
}
////set freeze time = 3s


//// Fire ////

// DecideFireType: decides if the next shot is ICE (returns true) or a BULLET
// (returns false). At random time steps the tower fires ice instead of bullets,
// but the ice shots may never exceed 20% of all the shots:
//   * allowIce : (IceShots + 1) <= 0.2 * (totalShots + 1), i.e. after this shot
//                the ice would still be at most 20% of all fires
//   * timeForIce : currentTime >= NextIceTime
// When both are true the tower fires ice and chooses randomly the next time it is
// allowed to fire ice again: NextIceTime = currentTime + (1 .. MaxIceWait).
bool Tower::DecideFireType(int currentTime)
{
    //ice never exceed 20% of all fires
    int totalShots = BulletShots + IceShots;
    bool allowIce = false;
    if ((IceShots + 1) <= 0.2 * (totalShots + 1))
    {
        allowIce = true;
    }

    //time for the next ice fire
    bool timeForIce = currentTime >= NextIceTime;
    if (allowIce && timeForIce)
    {
        int wait = 1 + rand() % MaxIceWait;
        NextIceTime = currentTime + wait;
        return true;
    }

    return false;
}

// CalcPriority: calculates the priority of an enemy; the tower shoots the enemies
// with the highest priority first. The formula uses four factors:
//     priority = 10 / distance + power + typeWeight - remainingReload
//   * distance        : a closer enemy is more dangerous
//   * power           : a stronger enemy is more dangerous
//   * type weight     : freezer = 3, healer = 2, any other type = 1
//   * remainingReload : time steps left until the enemy can act again (never
//                       negative); an enemy that is about to act has a higher
//                       priority than one that has just acted
double Tower::CalcPriority(Enemy* e, int currentTime) const
{
    double weight = 1; //Fighter_Type
    if (e->GetType() == Healer_Type)
    {
        weight = 2;
    }
    else if (e->GetType() == Freezer_Type)
    {
        weight = 3;
    }
    else if (e->GetType() == Berserker_Type)
    {
        weight = 3;    // dangerous enemy, the tower should target it early
    }
    else if (e->GetType() == Leech_Type)
    {
        weight = 2;
    }
    else if (e->GetType() == Poisoner_Type)
    {
        weight = 3;    // its poison stacks on the tower, so target it early

        double closeness = 10.0 / e->GetDistance();
        double power = e->GetPower();
        double remaining = e->GetNextActionTime() - currentTime;
        if (remaining < 0)  remaining = 0;
        double priority = closeness + power + weight - remaining;
        return priority;
    }
}

// SelectTargets: chooses the enemies to shoot in this time step. It walks over the
// active enemies of the region, inserts each one in a PriorityQueue with the
// priority of CalcPriority, and then extracts the N (MaxEnemies) enemies with the
// highest priority. The chosen enemies are stored in targets[] and their number is
// returned (it can be less than N if the region has fewer enemies).
// Complexity: O(n log n) for n active enemies.
int Tower::SelectTargets(LinkedList<Enemy*>& active, Enemy* targets[], int currentTime)
{
    PriorityQueue<Enemy*> PriQueue;
    Node<Enemy*>* current = active.getHead();

    //loop over the enemies list nodes
    //set them and their priority into PQ
    while (current != nullptr)
    {
        Enemy* e = current->getItem();
        double priority = CalcPriority(e, currentTime);
        PriQueue.insert(e, priority);

        current = current->getNext();
    }

    int count = 0;
    Enemy* target;
    //get the highest priority items
    while (count < MaxEnemies && PriQueue.extractMax(target))
    {
        targets[count] = target; // for Fire()
        count++;
    }
    return count;
}


//// Attacking ////

// Fire: the main function of the tower, called once per time step by Battle.
// Nothing happens if the tower is destroyed, frozen or has N <= 0. Otherwise:
//   1) SelectTargets chooses at most N enemies of the region
//   2) for every chosen enemy DecideFireType decides the type of the shot:
//      FireIce (the enemy is frozen) or FireBullet (the enemy takes damage)
//   3) the temporary targets array is deleted
// Each chosen enemy receives exactly one shot per time step.
void Tower::Fire(LinkedList<Enemy*>& active, int currentTime)
{
    if (IsDestroyed() || IsFrozen() || MaxEnemies <= 0)     return;

    Enemy** targets = new Enemy * [MaxEnemies]; //from input file

    int count = SelectTargets(active, targets, currentTime);

    for (int i = 0; i < count; i++)
    {
        if (DecideFireType(currentTime))
        {
            FireIce(targets[i], currentTime);
        }
        else
        {
            FireBullet(targets[i], currentTime);
        }
    }
    delete[] targets;
}

// FireBullet: shoots enemy e with a bullet. The damage is
//     DTE = (1 / distance) * TP * (1 / K)      with K = 2 for healers, 1 otherwise
// so a healer takes half of the damage. The first shot time of the enemy is
// recorded (statistics), the enemy takes the damage (Enemy::TakeDamage, which also
// records the kill time if it dies) and the bullet counter is increased.
void Tower::FireBullet(Enemy* e, int currentTime)
{
    double k = 1;   //Other types
    if (e->GetType() == Healer_Type)    k = 2;

    double damage = (1.0 / e->GetDistance()) * Power * (1.0 / k);

    e->SetFirstShotTime(currentTime);
    e->TakeDamage(damage, currentTime);
    BulletShots++;
}

// FireIce: shoots enemy e with ice instead of a bullet (no damage is caused).
// The enemy is frozen for 3 time steps if it is 10 meters or closer to the tower,
// otherwise for 1 time step. The freeze starts from the next time step. The first
// shot time of the enemy is recorded (statistics) and the ice counter is
// increased (used to keep the ice fires under 20% of all fires).
void Tower::FireIce(Enemy* e, int currentTime)
{
    int freezeSteps = 1;
    if (e->GetDistance() <= 10)     freezeSteps = 3;

    e->SetFirstShotTime(currentTime);
    e->Freeze(freezeSteps, currentTime + 1);   // freeze starts from the next step
    IceShots++;
}
//// Poison ////

// ReceivePoison: the tower receives poison from a Poisoner. The poison lasts
// PoisonDuration time steps: poisonPerStep is ADDED to every slot of PoisonSlots,
// on top of the poison that is still active (stacking). Like ice, poison has no
// effect on a frozen tower, and a destroyed tower ignores it.
void Tower::ReceivePoison(double poisonPerStep)
{
    if (Frozen || IsDestroyed())     return;

    for (int i = 0; i < PoisonDuration; i++)
        PoisonSlots[i] += poisonPerStep;
}

// ApplyPoison: called by Battle once at the start of every time step. It takes the
// poison damage of this step (PoisonSlots[0]), shifts all the slots forward by one
// step (the oldest poison expires) and then:
//   * if the tower is destroyed the remaining poison is cleared
//   * otherwise the damage is limited to PoisonCapPercent of the initial health
//     and applied with ReceiveDamage (so it is also counted in TotalDamage)
void Tower::ApplyPoison()
{
    double damage = PoisonSlots[0];

    for (int i = 0; i < PoisonDuration - 1; i++)    // shift: the oldest poison expires
        PoisonSlots[i] = PoisonSlots[i + 1];
    PoisonSlots[PoisonDuration - 1] = 0;

    if (IsDestroyed())
    {
        for (int i = 0; i < PoisonDuration; i++)    // a destroyed tower has nothing to poison
            PoisonSlots[i] = 0;
        return;
    }

    //total poison per step can never exceed a percentage of the initial health
    double cap = PoisonCapPercent * InitHealth;
    if (damage > cap)
        damage = cap;

    if (damage > 0)
        ReceiveDamage(damage);       // also adds to TotalDamage (used in the output file)
}

// IsPoisoned: returns true while any poison is still active on the tower.
bool Tower::IsPoisoned() const
{
    for (int i = 0; i < PoisonDuration; i++)
        if (PoisonSlots[i] > 0)
            return true;
    return false;
}


//// Reconstruction (Bonus) ////

// A tower is "low" when its health is below 20% of its initial health
const double Tower::LOW_HEALTH_PERCENT = 0.20;

// Returns true if the tower is still alive but its health is below 20% of InitHealth.
// A destroyed tower (health = 0) is NOT low: it is already destroyed, so its enemies
// are transported to the next region and it can not be rebuilt.
bool Tower::IsLowHealth() const
{
    if (IsDestroyed())
        return false;

    return Health < LOW_HEALTH_PERCENT * InitHealth;
}

// CanDonateHealth: returns true if this tower is allowed to give health to a low
// tower, which means it is alive and not low (its health is 20% or more of its
// initial health).
bool Tower::CanDonateHealth() const
{
    return !IsDestroyed() && !IsLowHealth();
}

// Goes over the towers one by one. For every LOW tower:
//   1) the "participants" are: the low tower itself + every tower that can donate
//      (other low towers and destroyed towers are NOT participants, so they keep
//       their own health untouched)
//   2) all the participants' health is added together
//   3) the total is divided equally between the participants
//
// Example (health shown as % of the initial health):
//     T1 = 19, T2 = 35, T3 = 50, T4 = 19
//   Turn of T1: T4 is low so it can not donate.
//               Participants = T1, T2, T3 -> (19 + 35 + 50) / 3 = 34.67 each
//   Turn of T4: now T1, T2, T3 are healthy (34.67) so they can donate.
//               Participants = all 4 towers -> (19 + 34.67 * 3) / 4 = 30.75 each
//   The total health of the castle never changes, it is only shared.
//
// Note: this assumes all the towers have the same initial health (this is what
// Castle::SetTowersData does), so the average can never be bigger than InitHealth.
void Tower::ReconstructTowers(Tower* towers[], int count)
{
    for (int i = 0; i < count; i++)
    {
        // only a low tower needs reconstruction
        if (!towers[i]->IsLowHealth())
            continue;

        // ---- step 1 & 2: find the participants and add their health ----
        bool takesPart[NoOfRegions] = { false };   // takesPart[j] = tower j shares its health
        takesPart[i] = true;                       // the low tower itself
        double totalHealth = towers[i]->Health;
        int participants = 1;

        for (int j = 0; j < count; j++)
        {
            if (j != i && towers[j]->CanDonateHealth())
            {
                takesPart[j] = true;
                totalHealth += towers[j]->Health;
                participants++;
            }
        }

        // nobody can help this tower (all the others are low or destroyed)
        if (participants == 1)
            continue;

        // ---- step 3: share the total health equally ----
        double share = totalHealth / participants;
        for (int j = 0; j < count; j++)
        {
            if (takesPart[j])
                towers[j]->SetHealth(share);
        }
    }
}