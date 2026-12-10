#include "Enemy.h"


// Constructor: stores the data read from the input file and gives every other
// attribute its starting value:
//   * Distance = d (MaxDistance = 60 by default: all enemies start 60 meters away)
//   * Health = OriginalHealth = r_health (original health is needed for the
//     "less than half health" rules and to limit healing)
//   * State = Inactive (it has not arrived yet), FirstShotTime = KilledTime = -1
//     (not shot / not killed yet) and FreezeEndTime = 0 (not frozen)
//   * LastActionTime = arrival - reload - 1, so GetNextActionTime() equals the
//     arrival time: the enemy can act in the same step it arrives, and then waits
//     the reload period between actions.
Enemy::Enemy(color r_c, REGION r_region, int r_id, int r_arrivalTime,
	double r_health, double r_power, int r_reloadPeriod,
	enemyType r_type, int d)
{
	ID = r_id;
	Clr = r_c;
	Region = r_region;
	Distance = d;
	Health = r_health;
	OriginalHealth = r_health;
	Power = r_power;
	State = Inactive;
	Type = r_type;
	ArrivalTime = r_arrivalTime;
	ReloadPeriod = r_reloadPeriod;
	LastActionTime = r_arrivalTime - r_reloadPeriod - 1;   // so the enemy can act at its arrival step
	FreezeEndTime = 0;
	FirstShotTime = -1;
	KilledTime = -1;
}

// Destructor: virtual (declared in the base class), so deleting an Enemy* that
// really points to a Fighter / Healer / Freezer / Poisoner calls the right
// destructor. Nothing needs to be released here.
Enemy::~Enemy()
{}

// GetColor: returns the color used by the GUI to draw this enemy (each enemy type
// has its own color).
color Enemy::GetColor() const
{
	return Clr;
}

// GetRegion: returns the region (A, B, C or D) the enemy is attacking at the
// moment. It changes when the enemy is transported to another region.
REGION Enemy::GetRegion() const
{
	return Region;
}




//getter functions
// GetDistance: returns the current distance (in meters) between the enemy and
// the tower of its region. It is used by the damage formulas and by the GUI.
int Enemy::GetDistance() const {
	return Distance;
}

// GetID: returns the unique sequence number (S) of the enemy from the input file.
int Enemy::GetID() const {
	return ID;
}

// GetType: returns the type of the enemy (Fighter_Type, Healer_Type, Freezer_Type
// or Poisoner_Type). Used for the status bar counters and the tower priority.
enemyType Enemy::GetType() const
{
	return Type;
}

// GetHealth: returns the current health of the enemy.
double Enemy::GetHealth() const {
	return Health;
}

// GetOriginalHealth: returns the health the enemy started with (used to know if
// it is below half health, and as the upper limit of healing).
double Enemy::GetOriginalHealth() const {
	return OriginalHealth;
}

// GetPower: returns the power of the enemy (POW from the input file).
double Enemy::GetPower() const {
	return Power;
}

// GetArrivalTime: returns the time step at which the enemy arrives (T from the
// input file). Used to move it from the inactive to the active list and to
// calculate FD and the kill time.
int Enemy::GetArrivalTime() const {
	return ArrivalTime;
}

// GetReloadPeriod: returns the number of time steps the enemy must wait after an
// action before it can act again.
int Enemy::GetReloadPeriod() const {
	return ReloadPeriod;
}

// GetState: returns the state of the enemy (Inactive, Active, Frozen or Killed).
enemyState Enemy::GetState() const {
	return State;
}

// GetNextActionTime: returns the first time step in which the enemy is allowed
// to act again = LastActionTime + ReloadPeriod + 1. Example: an enemy that acted
// at step 5 with reload period 3 waits steps 6, 7, 8 and acts again at step 9.
// The tower also uses it to know how long the enemy still has to reload.
int Enemy::GetNextActionTime() const {   //important
	return (LastActionTime + ReloadPeriod + 1);
}
//setter functions 
// SetDistance: sets the distance to d only if it is between MinDistance (2) and
// MaxDistance (60); any value outside this range resets the distance to
// MaxDistance.
void Enemy::SetDistance(int d)  // important // max = 60 and min 2 // instructions from pdf ###
{
	if (d >= MinDistance && d <= MaxDistance)
		Distance = d;
	else
		Distance = MaxDistance;
}

// SetID: changes the ID of the enemy.
void Enemy::SetID(int id) {
	ID = id;
}

// SetHealth: sets the current health to the given value (no limits are applied
// here; TakeDamage and Heal keep the value in the correct range).
void Enemy::SetHealth(double health) {
	Health = health;
}

// SetOriginalHealth: changes the original (starting) health of the enemy.
void Enemy::SetOriginalHealth(double health) {
	OriginalHealth = health;
}

// SetPower: changes the power of the enemy.
void Enemy::SetPower(double power) {
	Power = power;
}

// SetArrivalTime: changes the arrival time of the enemy.
void Enemy::SetArrivalTime(int time) {
	ArrivalTime = time;
}

// SetReloadPeriod: changes the reload period of the enemy.
void Enemy::SetReloadPeriod(int period) {
	ReloadPeriod = period;
}

// SetState: changes the state of the enemy. Battle sets Active when the enemy
// arrives and Killed when it dies; FileManager sets Inactive when it creates it.
void Enemy::SetState(enemyState state) {
	State = state;
}

// SetFirstShotTime: records the time step in which a tower shot this enemy for
// the first time (bullet or ice). It is only stored once: if a first shot time
// already exists (not -1) the call is ignored. It is needed for FD, KD and LT.
void Enemy::SetFirstShotTime(int time) {
	if (FirstShotTime == -1)      // record the first shot only once
		FirstShotTime = time;
}

// SetRegion: moves the enemy to region r. Used when the tower of its region is
// destroyed and the enemy is transported to the next alive region (the distance
// is not changed).
void Enemy::SetRegion(REGION r) {
	Region = r;
}

// SetKilledTime: records the time step in which the enemy was killed (needed for
// KD, LT and the kill time KTS of the output file).
void Enemy::SetKilledTime(int time) {
	KilledTime = time;
}

// statistics functions 
// GetFD: First-Shot Delay = time of the first shot - arrival time. It is how long
// the enemy lived before a tower shot it for the first time. Only meaningful
// after the enemy has been shot.
int Enemy::GetFD() const {
	return (FirstShotTime - ArrivalTime);
}

// GetKD: Kill Delay = killed time - time of the first shot. It is how long the
// tower needed to kill the enemy after it started shooting it. Only meaningful
// after the enemy has been killed.
int Enemy::GetKD() const {
	return (KilledTime - FirstShotTime);
}

// GetLT: Lifetime = FD + KD = killed time - arrival time. It is the total time
// the enemy stayed alive after arriving.
int Enemy::GetLT() const {
	return (GetFD() + GetKD());
}

// DecrementDist: moves the enemy one meter closer to the tower (Distance - 1).
// The distance never becomes smaller than MinDistance (2 meters).
void Enemy::DecrementDist() // important // call each time step by move //
{
	if (Distance > MinDistance)
		Distance--;
}
// Movement
// Move: called once per time step by Battle for every active enemy.
//   1) A frozen enemy can not move (CanMove).
//   2) An enemy whose health is less than half of its original health is slower:
//      it moves only one meter every 2 time steps (it moves when
//      currentTime - ArrivalTime is even and waits in the other steps).
//   3) Otherwise it moves one meter (DecrementDist).
// An enemy can move while it is reloading; only attacking / healing is not
// allowed during the reload period.
void Enemy::Move(int currentTime) {
	if (!CanMove(currentTime))
		return;

	// health below half: move one meter every 2 time steps
	if (Health < OriginalHealth / 2 && (currentTime - ArrivalTime) % 2 != 0)
		return;

	DecrementDist();
}

// CanMove: returns true if the enemy is allowed to move in this time step,
// which is only when it is NOT frozen (frozen enemies can not move or attack).
bool Enemy::CanMove(int currentTime) const {//importNT // can not move if enemy is frozen 
	if (IsFrozen(currentTime)) {
		return false;
	}
	else {
		return true;
	}
};


// Health
// TakeDamage: applies a tower bullet to the enemy. Called by Tower::FireBullet.
//   * An enemy that is already killed is ignored.
//   * The first shot time is recorded if it is the first hit (statistics).
//   * The damage is subtracted from the health; if the health becomes 0 or less it
//     is set to exactly 0 and the killed time is recorded. Battle later moves the
//     killed enemy out of the active list (CollectKilledEnemies).
void Enemy::TakeDamage(double damage, int currentTime) {// immmmportant
	//called bt attack tower
	if (!IsKilled()) {

		// Record first hit time only once
		if (FirstShotTime == -1) {  //need for STATISTICS(KD & FD & LT)
			SetFirstShotTime(currentTime);
		}

		SetHealth(GetHealth() - damage);

		if (GetHealth() <= 0) {
			SetHealth(0); //the enemy is die
			SetKilledTime(currentTime); //need for STATISTICS(KD & LT)
		}
	}
}

// IsKilled: returns true if the health is 0 or less (the enemy is dead).
bool Enemy::IsKilled() const {
	if (GetHealth() <= 0) {
		return true;
	}
	else {
		return false;
	}
}

// Heal: increases the health by "amount" (called by a Healer). A killed enemy
// can not be healed, and the health is never allowed to go above the original
// health.
void Enemy::Heal(double amount) { // important // call by healer to oncrease health of emeny 
	if (!IsKilled()) {
		SetHealth(GetHealth() + amount);

		if (GetHealth() > GetOriginalHealth()) {  // ÚáÔÇä áæ ÇáÒíÇÏå ÎáÊ ÕÍÊå ÇßÈÑ ãä ÇáãÚÊÇÏ æÏÇ ãíäÝÚÔ
			SetHealth(GetOriginalHealth());
		}
	}
}

// Actions
// CanAct: returns true if the enemy may attack / heal / freeze in this time step.
// It is false while the enemy is frozen, and false while it is still reloading
// (currentTime is smaller than GetNextActionTime()).
bool Enemy::CanAct(int currentTime) const { // important
	if (IsFrozen(currentTime)) {
		return false;
	}

	if (currentTime >= GetNextActionTime()) {
		return true;
	}

	return false;
}

// UpdateNextActionTime: called by the enemy after it acts. It stores the current
// time as the last action time, which starts the reload period (the next action
// is allowed at LastActionTime + ReloadPeriod + 1).
void Enemy::UpdateNextActionTime(int currentTime) {
	LastActionTime = currentTime;
}
// Freeze
// Freeze: freezes the enemy (called when a tower fires ice at it). The freeze
// lasts from currentTime until currentTime + duration (FreezeEndTime). A frozen
// enemy can not move or act.
void Enemy::Freeze(int duration, int currentTime) {// important // call by freezer to freeze enmey
	FreezeEndTime = currentTime + duration;
}

// IsFrozen: returns true while currentTime is before the freeze end time.
bool Enemy::IsFrozen(int currentTime) const {
	if (currentTime < FreezeEndTime) {
		return true;
	}
	else {
		return false;
	}
}