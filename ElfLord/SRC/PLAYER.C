/**
 * Player.c
 * Author: Eric Hooks, 2026
 * Purpose: To define player related functionality.
 */
#include "HEADER/PLAYER.H"
#include "HEADER/INV.H"
#include "HEADER/MAP.H"
#include "HEADER/STATS.H"
#include "HEADER/VEC2F.H"
#include "HEADER/MSGA.H"
#include "HEADER/MCELLTYP.H"
#include "HEADER/ENEMY.H"
#include "HEADER/ENTITY.H"
#include "HEADER/ENTTYP.H"
#include "HEADER/ITEM.H"
#include <stdlib.h>
#include <stdio.h>
#include <math.h>
#include <time.h>

/**
 * Function to initialize the player.
 */
Player* initPlayer() {
	//Create a player
	Player* p = malloc(sizeof *p);

	//Initialize the player's inventory
	p->inv = initInventory();

	//Set initial player values
	p->name = "Desryn\0";
	p->pPos.x = 3.5;
	p->pPos.y = 3.5;
	p->angle = ((3 * M_PI) / 2);
	p->moveSpeed = .15f;
	p->rotSpeed = .1f;
	p->fov = M_PI / 3;	

	calculatePlayerStats(p);	

	return p;
}

/**
 * Function to destroy the player.
 */
void destroyPlayer(Player* p) {
	//Destory the inventory
	destroyInventory(p->inv);

	free(p);
}

/**
 * Function to move the player.
 */
void movePlayer(Game* g, float mAmnt) {
	Player* p = g->p;

	//Variable for the area the player is walking to
	MapCell* mcX;
	MapCell* mcY;
	char status[30];

	//Calculate the player's movement
	float nextX = p->pPos.x + (float)(cos(p->angle) * mAmnt);
	float nextY = p->pPos.y + (float)(sin(p->angle) * mAmnt);

	mcX = getMapCell(g->currMap, nextX, p->pPos.y);
	if(mcX->cType == M_CELL_EMPTY) {
		p->pPos.x = nextX;
	}

	mcY = getMapCell(g->currMap, p->pPos.x, nextY);
	if(mcY->cType == M_CELL_EMPTY) {
		p->pPos.y = nextY;
	}

	//We didn't move
	if(mcX->cType != M_CELL_EMPTY) {
		sprintf(status, "You hit a %s.", mcX->mapCellName);
		addMessage(&g->msgA, status);
	}

	else if(mcY->cType != M_CELL_EMPTY) {
		sprintf(status, "You hit a %s.", mcY->mapCellName);
		addMessage(&g->msgA, status);
	}
}

/**
 * Function to rotate the player.
 */
void rotatePlayer(Player* p, double amount) {
	p->angle += amount;

	if(p->angle < 0.0) {
		p->angle += M_PI * 2.0;
	}

	else if(p->angle >= M_PI * 2.0) {
		p->angle -= M_PI * 2.0;
	}
}

/**
 * Function to calculate the player stats.
 */
void calculatePlayerStats(Player* p) {
	p->gold = 35;
	p->level = 1;
	(p->stat).currExp = 0;
	(p->stat).str = (rand() % 10) + 1;
	(p->stat).con = (rand() % 10) + 1;
	(p->stat).dex = (rand() % 10) + 1;
	(p->stat).luck = (rand() % 10) + 1;
	(p->stat).intel = (rand() % 10) + 1;
	(p->stat).nextExp = (int)floor(50 + (p->level * 0.10f));
	(p->stat).totalExp = 0;

	p->maxHP = 30 + (4 * (p->stat).con) + (5 * (p->level - 1));

	if(p->maxHP < 50) {
		p->maxHP = 50;
	}

	p->currHP = p->maxHP;

	p->maxMP = 10 + (2 * (p->stat).intel) + (3 * (p->level -1));

	if(p->maxMP < 20) {
		p->maxMP = 20;
	}

	p->currMP = p->maxMP;
}

/**
 * Function to give a player an item.
 */
void givePlayerItem(Player* p, Game* g, Item* item) {
	char status[30];

	//Check to see if the item is concrete
	if(item->concrete) {
		//Add the item to the player's inventory
		addItemToInventory(p->inv, item);

		sprintf(status, "You got a %s.", item->name);
		addMessage(&g->msgA, status);
	}

	else {
		//Give the player the item's value
		p->gold += item->price;

		//Display the amount
		sprintf(status, "You got %d gold.", item->price);
		addMessage(&g->msgA, status);
	}
}

/**
 * Function to melee attack an enemy.
 */
void meleeAttackEnemy(Player* p, Game* g, Entity* e) {
	int hChance = (rand() % 10) + 1;
	int dmg = 0;
	char msg[30];

	if(e->type == E_ENEMY) {
		if(hChance < 5) {
			//Miss
			sprintf(msg, "You missed %s.", (e->ent.enemy)->name);
			addMessage(&g->msgA, msg);	
		}

		else {
			//Hit
			dmg = calculatePlayerMeleeHitDamage(p, e);
			(e->ent.enemy)->currHP -= dmg;

			sprintf(msg, "You hit for %d damage.", dmg);
			addMessage(&g->msgA, msg);

			//Check to see if the enemy died
			if((e->ent.enemy)->currHP <= 0) {
				//Entity died
				e->active = 0;

				//Swap out for health
				if(((rand() % 10) + 1) >= 5) {
					e->ent.enemy = NULL;
					e->ent.item = initItem();
					(e->ent.item)->name = "Health";
					e->spriteType = I_HEALTH;
					e->type = E_ITEM;
					e->active = 1;
				}
			}
		}
	}
}

/**
 * Function to calculate player melee hit damage.
 */
int calculatePlayerMeleeHitDamage(Player* p, Entity* e) {
	Enemy* em = e->ent.enemy;
	int dmg = 0;

	//Take into account enemy armor, resistences, etc.

	dmg += (rand() % 10) + 1;

	if(dmg < 3) {
		dmg = 3;
	}

	dmg *= p->stat.str;

	return dmg;
}
