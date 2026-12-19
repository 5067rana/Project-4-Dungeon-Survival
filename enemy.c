#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "enemy.h"

typedef struct
{
    const char *name;
    int x;
    int y;
} SpawnPoint;

/* Spawn points for each floor (all verified floor tiles, away from the start).
   A NULL name ends the list for that floor. The boss only appears on floor 3. */
static const SpawnPoint spawnTable[MAX_LEVELS][3] = {
    { {"Goblin", 15, 4},    {"Skeleton", 22, 15}, {NULL, 0, 0} },
    { {"Goblin", 12, 3},    {"Skeleton", 15, 13}, {"Orc", 32, 3} },
    { {"Skeleton", 12, 12}, {"Orc", 24, 14},      {"Dungeon Boss", 36, 14} }
};

/* Fills in health, damage and defence for the named enemy type. */
static void setEnemyStats(Enemy *e, const char *name)
{
    strcpy(e->name, name);

    if (strcmp(name, "Goblin") == 0)
    {
        e->health = 30;  e->damage = 5;  e->defence = 2;
    }
    else if (strcmp(name, "Skeleton") == 0)
    {
        e->health = 50;  e->damage = 8;  e->defence = 3;
    }
    else if (strcmp(name, "Orc") == 0)
    {
        e->health = 100; e->damage = 12; e->defence = 5;
    }
    else
    {
        e->health = 200; e->damage = 25; e->defence = 10;
    }
    e->alive = 1;
}

void createEnemies(Enemy enemies[], int *enemyCount, int level)
{
    int count = 0;

    memset(enemies, 0, sizeof(Enemy) * (size_t)MAX_ENEMIES);

    if (level >= 1 && level <= MAX_LEVELS)
    {
        for (int i = 0; i < 3 && spawnTable[level - 1][i].name != NULL; i++)
        {
            setEnemyStats(&enemies[count], spawnTable[level - 1][i].name);
            enemies[count].x = spawnTable[level - 1][i].x;
            enemies[count].y = spawnTable[level - 1][i].y;
            count++;
        }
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

/* Random damage variation: each attack is changed by -DAMAGE_VARIANCE .. +DAMAGE_VARIANCE */
#define DAMAGE_VARIANCE 3

static int randomDamageRoll(void)
{
    return (rand() % (2 * DAMAGE_VARIANCE + 1)) - DAMAGE_VARIANCE;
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

        damage = playerDamage + randomDamageRoll() - enemies[enemyIndex].defence;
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
        damage = enemies[enemyIndex].damage + randomDamageRoll() - playerDefence;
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