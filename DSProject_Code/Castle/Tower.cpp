#include "Tower.h"
#include "..\Enemies\Enemy.h"
#include "..\Data_structure\LinkedList.h"
#include "..\Data_structure\PriorityQueue.h"
#include <cstdlib>
#include <cmath>

//// Initialization ////

//Sets the tower to default values (zero) until the real data arrives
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

//Receives the input file data (region, TH, N, TP) and stores it in the attributes. 
//Called from Castle::SetTowersData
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

void Tower::SetRegion(REGION r)
{
    Region = r;
}
void Tower::SetMaxTargets(int n)
{
    MaxEnemies = n;
}
void Tower::SetFirePower(double p)
{
    Power = p;
}

//////////////////////////////////

//Sets the health. If the value is zero or less, health becomes 0 (the tower is killed)
void Tower::SetHealth(double h)
{
    if (h > 0)
        Health = h;
    else
        Health = 0;
}

//Returns the current health, used by the status bar
double Tower::GetHealth() const
{
    return Health;
}

//Returns the region this tower protects
REGION Tower::GetRegion() const
{
    return Region;
}

//Returns the tower power
double Tower::GetFirePower() const
{
    return Power;
}

//Returns N, the maximum number of enemies per time step
int Tower::GetMaxTargets() const
{
    return MaxEnemies;
}

//Returns the total damage taken, 
//used by the output file
double Tower::GetTotalDamage() const
{
    return TotalDamage;
}

//Returns true if health is zero or less
//// Health <= 0
bool Tower::IsDestroyed() const
{
    return Health <= 0;
}

//Returns true if the tower is frozen
bool Tower::IsFrozen() const
{
    return Frozen;
}


//// Attacks ////

//Decreases health and increases TotalDamage. Called by the Fighter
//// Damage (fighter -> tower) = (K / distance) * power
void Tower::ReceiveDamage(double d)
{
    if (d > Health)     d = Health;   // damage cannot exceed the remaining health
    SetHealth(Health - d);
    TotalDamage += d;
}

//Adds to the accumulated ice, and freezes the tower when the threshold is reached. 
//Called by the Freezer. Ignored if the tower is already frozen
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

//Called at the start of each step to release the tower, 
//since freezing lasts one time step
void Tower::UpdateFreezeState()
{
    Frozen = false;
}
////set freeze time = 3s


//// Fire ////

//Randomly decides between bullet and ice, 
//// with ice never exceeding 20% of all fires
//// At random time steps the tower fires ice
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

//Computes the priority of one enemy using a formula
//with at least three factors (distance, power, type, remaining reload, ...)
//* priority = 10.0 / distance + power + typeWeight - remainingReload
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
    }
    double closeness = 10.0 / e->GetDistance();
    double power = e->GetPower();
    double remaining = e->GetNextActionTime() - currentTime;
    if (remaining < 0)  remaining = 0;
    double priority = closeness + power + weight - remaining;
    return priority;
}

//Picks the N highest-priority enemies from the active list, 
//stores them in targets[], and returns their count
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

//The main function. Returns if the tower is destroyed or frozen; 
//otherwise selects the targets and fires a bullet or ice at each one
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

//Computes DTE and applies it to the enemy (K = 2 for healers), 
//and records the first shot time
//// Damage (tower -> enemy) = (1 / distance) * TP * (1 / K)
void Tower::FireBullet(Enemy* e, int currentTime)
{
    double k = 1;   //Other types
    if (e->GetType() == Healer_Type)    k = 2;

    double damage = (1.0 / e->GetDistance()) * Power * (1.0 / k);

    e->SetFirstShotTime(currentTime);
    e->TakeDamage(damage, currentTime);
    BulletShots++;
}

//Computes the freeze duration, freezes the enemy, and records the first shot time
//* freezeSteps = 3 if distance <= 10, otherwise 1 
void Tower::FireIce(Enemy* e, int currentTime)
{
    int freezeSteps = 1;
    if (e->GetDistance() <= 10)     freezeSteps = 3;

    e->SetFirstShotTime(currentTime);
    e->Freeze(freezeSteps, currentTime + 1);   // freeze starts from the next step
    IceShots++;
}
//// Poison ////

//Called by the Poisoner. The new poison lasts PoisonDuration time steps
//and is ADDED on top of any poison that is still active (stacking).
//Like ice, it has no effect on a frozen tower
void Tower::ReceivePoison(double poisonPerStep)
{
    if (Frozen || IsDestroyed())     return;

    for (int i = 0; i < PoisonDuration; i++)
        PoisonSlots[i] += poisonPerStep;
}

//Called once at the start of every time step by Battle.
//Takes the poison damage of this step, then shifts the slots forward by one step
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

//Returns true while any poison is still active (used by the status bar)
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

// A tower can give health to others only if it is alive and NOT low
// (health is 20% or more of its initial health)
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