/**
 * Enemmy.h
 * Author: Eric Hooks, 2026
 * Purpose: To define the enemey structure.
 */

#include "STATS.H"

//Forward delcare the Game structure
typedef struct game_t Game;
typedef struct player_t Player;
typedef struct entity_t Entity;

#ifndef ENEMY_H
#define ENEMY_H

//Define the enemy structure
typedef struct {
	//Variable for the enemy's name
	char* name;

	//Variable for the enemy's health
	int currHP;

	//Variabel for the enemy's max health
	int maxHP;

	//Variable for the enemy's current level
	int level;

	//Variable for the enemy's mp
	int currMP;

	//Variable for the enemy's max mp
	int maxMP;

	//Variable for the enemy's gold
	int gold;

	//Variable for the enemy's stats
	Stats stat;

	//Variable for the enemy's angle
	float angle;
} Enemy;

/**
 * Function to initialize the enemy.
 */
Enemy* initEnemy(char* name);

/**
 * Function to destroy the enemy.
 */
void destroyEnemy(Enemy* e);

/**
 * Function to move the enemy.
 */
void moveEnemy(Enemy* e, Game* g, Entity* ent, float mAmnt);

/**
 * Function to rotate the enemy.
 */
void rotateEnemy(Enemy* e, double amount);

/**
 * Function to calculate the enemy stats.
 */
void calculateEnemyStats(Enemy* e);

/**
 * Function to melee attack the player.
 */
void meleeAttackPlayer(Enemy* e, Game* g, Player* p);

/**
 * Function to calculate enemy melee hit damage.
 */
int calculateEnemyMeleeHitDamage(Enemy* e, Player* p);

#endif
