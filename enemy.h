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
#endif