#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "enemy.h"

void createEnemies(Enemy enemies[], int *enemyCount)
{
    int count = 4;
    if (count > MAX_ENEMIES)
    {
        count = MAX_ENEMIES;
    }

    memset(enemies, 0, sizeof(Enemy) * (size_t)MAX_ENEMIES);

    if (count > 0)
    {
        strcpy(enemies[0].name, "Goblin");
        enemies[0].health = 30;
        enemies[0].damage = 5;
        enemies[0].defence = 2;
        enemies[0].x = 5;
        enemies[0].y = 5;
        enemies[0].alive = 1;
    }

    if (count > 1)
    {
        strcpy(enemies[1].name, "Skeleton");
        enemies[1].health = 50;
        enemies[1].damage = 8;
        enemies[1].defence = 3;
        enemies[1].x = 10;
        enemies[1].y = 10;
        enemies[1].alive = 1;
    }

    if (count > 2)
    {
        strcpy(enemies[2].name, "Orc");
        enemies[2].health = 100;
        enemies[2].damage = 12;
        enemies[2].defence = 5;
        enemies[2].x = 15;
        enemies[2].y = 15;
        enemies[2].alive = 1;
    }

    if (count > 3)
    {
        strcpy(enemies[3].name, "Dungeon Boss");
        enemies[3].health = 200;
        enemies[3].damage = 25;
        enemies[3].defence = 10;
        enemies[3].x = 20;
        enemies[3].y = 18;
        enemies[3].alive = 1;
    }

    if (enemyCount != NULL)
    {
        *enemyCount = count;
    }
}

void showEnemies(const Enemy enemies[], int enemyCount)
{
    if (enemies == NULL || enemyCount <= 0)
        return;

    if (enemyCount > MAX_ENEMIES)
        enemyCount = MAX_ENEMIES;

    for (int i = 0; i < enemyCount; i++)
    {
        if (enemies[i].alive == 1)
        {
            printf("\nEnemy: %s", enemies[i].name);
            printf("\nHealth: %d", enemies[i].health);
            printf("\nDamage: %d\n", enemies[i].damage);
        }
    }
}

/* Returns 1 if an enemy may step onto (x, y): inside the map, not a wall,
   not the player's tile and not occupied by another living enemy. */
static int isEnemyTileFree(const char map[DUNGEON_H][DUNGEON_W + 1],
                           const Enemy enemies[], int enemyCount, int self,
                           int x, int y, int playerX, int playerY)
{
    if (x < 0 || x >= DUNGEON_W || y < 0 || y >= DUNGEON_H)
        return 0;
    if (map[y][x] == TILE_WALL)
        return 0;
    if (x == playerX && y == playerY)
        return 0;
    for (int j = 0; j < enemyCount; j++)
    {
        if (j != self && enemies[j].alive == 1 &&
            enemies[j].x == x && enemies[j].y == y)
            return 0;
    }
    return 1;
}

void moveEnemies(Enemy enemies[], int enemyCount, int playerX, int playerY,
                 const char map[DUNGEON_H][DUNGEON_W + 1])
{
    if (enemies == NULL || enemyCount <= 0)
        return;

    if (enemyCount > MAX_ENEMIES)
        enemyCount = MAX_ENEMIES;

    for (int i = 0; i < enemyCount; i++)
    {
        if (enemies[i].alive != 1)
            continue;

        int dx = playerX - enemies[i].x;
        int dy = playerY - enemies[i].y;
        int distance = abs(dx) + abs(dy);

        /* Idle if far away; already next to the player, so stay and fight */
        if (distance > 5 || distance <= 1)
            continue;

        int stepX = (dx > 0) - (dx < 0);
        int stepY = (dy > 0) - (dy < 0);

        /* Move one tile along the longer axis first, else try the other axis */
        if (abs(dx) >= abs(dy))
        {
            if (stepX != 0 && isEnemyTileFree(map, enemies, enemyCount, i,
                    enemies[i].x + stepX, enemies[i].y, playerX, playerY))
                enemies[i].x += stepX;
            else if (stepY != 0 && isEnemyTileFree(map, enemies, enemyCount, i,
                    enemies[i].x, enemies[i].y + stepY, playerX, playerY))
                enemies[i].y += stepY;
        }
        else
        {
            if (stepY != 0 && isEnemyTileFree(map, enemies, enemyCount, i,
                    enemies[i].x, enemies[i].y + stepY, playerX, playerY))
                enemies[i].y += stepY;
            else if (stepX != 0 && isEnemyTileFree(map, enemies, enemyCount, i,
                    enemies[i].x + stepX, enemies[i].y, playerX, playerY))
                enemies[i].x += stepX;
        }
    }
}

void playerAttack(Enemy enemies[], int enemyCount, int enemyIndex, int playerDamage)
{
    int damage;
    int critical;

    if (enemies == NULL || enemyIndex < 0 || enemyIndex >= enemyCount || enemyIndex >= MAX_ENEMIES)
        return;

    if (enemies[enemyIndex].alive == 1)
    {
        critical = rand() % 5;

        damage = playerDamage - enemies[enemyIndex].defence;
        if (damage < 1)
            damage = 1;

        if (critical == 0)
        {
            damage = damage * 2;
            printf("\nCritical Hit!");
        }

        enemies[enemyIndex].health -= damage;

        printf("\nYou attacked %s!", enemies[enemyIndex].name);
        printf("\nDamage: %d", damage);

        if (enemies[enemyIndex].health <= 0)
        {
            enemies[enemyIndex].health = 0;
            enemies[enemyIndex].alive = 0;
            printf("\n%s has been defeated!", enemies[enemyIndex].name);
        }

        printf("\nRemaining Health: %d\n", enemies[enemyIndex].health);
    }
    else
    {
        printf("\nThis enemy is already defeated!\n");
    }
}

void enemyAttack(const Enemy enemies[], int enemyCount, int enemyIndex,
                 int *playerHealth, int playerDefence)
{
    int damage;

    if (enemies == NULL || playerHealth == NULL)
        return;

    if (enemyIndex < 0 || enemyIndex >= enemyCount || enemyIndex >= MAX_ENEMIES)
        return;

    if (enemies[enemyIndex].alive == 1)
    {
        damage = enemies[enemyIndex].damage - playerDefence;
        if (damage < 1)
            damage = 1;

        if (strcmp(enemies[enemyIndex].name, "Dungeon Boss") == 0 && enemies[enemyIndex].health <= 100)
        {
            damage += 10;
            printf("\nDungeon Boss uses POWER ATTACK!");
        }

        *playerHealth -= damage;
        if (*playerHealth < 0)
            *playerHealth = 0;

        printf("\n%s attacked you!", enemies[enemyIndex].name);
        printf("\nDamage: %d", damage);
        printf("\nYour remaining health: %d\n", *playerHealth);
    }
}