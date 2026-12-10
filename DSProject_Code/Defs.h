#pragma once

#define NoOfRegions 4
#define MaxDistance  60         // the maximum distance between any enemy and its tower
#define MinDistance  2          // the minimum distance between any enemy and its tower
#define MaxVerticalEnemies  15   // the maximum number of enemies that can be drawn
                                 // if they are in the same region and same distance
                                 // (will be drawn vertical to each other)
#define MaxEnemyCount 300       // the maximum number of enemies the application can work on
#define TowerInitHealth 200
#define MaxIceWait 30               // max steps to wait between two ice fires of a tower
#define PoisonDamageDivisor  3      // poison per step = (Power / Distance) / 3 (much weaker than a fighter shot)
#define PoisonDuration       5      // time steps every poison shot lasts
#define PoisonCapPercent     0.05   // poison damage per step can never exceed 5% of the tower's initial health
#define BerserkerMaxRage 2.0         // damage multiplier when the berserker is almost dead
#define LeechRatio 0.5               // fraction of the damage that the leech takes as health
                                    //The four regions: A, B, C , and D
enum REGION {	
	A_REG,
	B_REG,
	C_REG,
	D_REG
};


// Possible results of the game (used by Battle and FileManager).
enum GameStatus
{
	GAME_WIN,     // all enemies are killed
	GAME_LOSS,    // all towers are destroyed
	GAME_DRAWN    // anything else
};


enum enemyState {
	Active,
	Inactive,
	Frozen,
	Killed
};

enum enemyType {
	Fighter_Type,
	Healer_Type,
	Freezer_Type,
	Poisoner_Type,
	Berserker_Type,
	Leech_Type
};
enum MenuItem
{
	//Note: menu icons are ordered here as they appear in menu
	//If you want to change the menu icons order, change the order here

	MENU_LOAD,
	MENU_EXIT,

				
	MENU_ITM_COUNT	//no. of menu icons ==> This should be the last line in this enum
};

struct Point
{
	int x;
	int y;
	Point(int a=0, int b=0)	//constructor
	{ x=a;	y=b;	}
};