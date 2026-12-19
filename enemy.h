#ifndef ENEMY_H
#define ENEMY_H

#include "game.h"
#include "map.h"

/* Enemy management and combat functions */

void showEnemies(const Enemy enemies[], int enemyCount);
void createEnemies(Enemy enemies[], int *enemyCount, int level);
void moveEnemies(Enemy enemies[], int enemyCount, int playerX, int playerY,
                 const char map[DUNGEON_H][DUNGEON_W + 1]);
void playerAttack(Enemy enemies[], int enemyCount, int enemyIndex, int playerDamage);
void enemyAttack(const Enemy enemies[], int enemyCount, int enemyIndex,
                 int *playerHealth, int playerDefence);

#endif