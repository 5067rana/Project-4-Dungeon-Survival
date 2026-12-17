<<<<<<< HEAD
#ifndef ENEMY_H
#define ENEMY_H

#include "game.h"

void showEnemies(const Enemy enemies[], int enemyCount);
void createEnemies(Enemy enemies[], int *enemyCount);
void moveEnemies(Enemy enemies[], int enemyCount, int playerX, int playerY);
void playerAttack(Enemy enemies[], int enemyCount, int enemyIndex, int playerDamage);
void enemyAttack(const Enemy enemies[], int enemyCount, int enemyIndex,
                 int *playerHealth, int playerDefence);

=======
#ifndef ENEMY_H
#define ENEMY_H

struct Enemy {
    char name[30];
    int health;
    int damage;
    int defence;
    int x, y;
    int alive;
};

void showEnemies(struct Enemy enemies[]);
void createEnemies(struct Enemy enemies[]);
void moveEnemies(struct Enemy enemies[], int playerX, int playerY);
void playerAttack(struct Enemy enemies[], int enemyIndex, int playerDamage);
void enemyAttack(struct Enemy enemies[], int enemyIndex,
                 int *playerHealth, int playerDefence);
>>>>>>> 7e645115a0881f2116e4cf86493a25805939b53a
#endif