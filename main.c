#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "map.h"
#include "movement.h"
#include "game.h"
#include "enemy.h"

static void clearScreen(void) {
#ifdef _WIN32
    system("cls");
#else
    system("clear");
#endif
    fflush(stdout);
}

static void drawMapWithEnemies(const char map[DUNGEON_H][DUNGEON_W + 1],
                               const Enemy enemies[], int enemyCount,
                               int px, int py) {
    char display[DUNGEON_H][DUNGEON_W + 1];
    for (int r = 0; r < DUNGEON_H; r++) {
        strcpy(display[r], map[r]);
    }
    for (int i = 0; i < enemyCount && i < MAX_ENEMIES; i++) {
        if (enemies[i].alive == 1 &&
            enemies[i].y >= 0 && enemies[i].y < DUNGEON_H &&
            enemies[i].x >= 0 && enemies[i].x < DUNGEON_W) {
            display[enemies[i].y][enemies[i].x] = enemies[i].name[0];
        }
    }
    drawMap(display, px, py);
}

static void flushLine(void) {
    int ch;
    while ((ch = getchar()) != '\n' && ch != EOF) {}
}

static void syncSaveMap(char dst[ROWS][COLS], const char src[DUNGEON_H][DUNGEON_W + 1]) {
    for (int r = 0; r < ROWS; r++) {
        for (int c = 0; c < COLS; c++) {
            dst[r][c] = (r < DUNGEON_H && c < DUNGEON_W) ? src[r][c] : '#';
        }
    }
}

static void applyLoadedMap(char dst[DUNGEON_H][DUNGEON_W + 1], const char src[ROWS][COLS]) {
    for (int r = 0; r < DUNGEON_H; r++) {
        for (int c = 0; c < DUNGEON_W; c++) {
            dst[r][c] = (r < ROWS && c < COLS) ? src[r][c] : '#';
        }
        dst[r][DUNGEON_W] = '\0';
    }
}

static int findNearestEnemy(const Enemy enemies[], int enemyCount, int px, int py, int maxDist) {
    int bestIdx = -1;
    int bestDist = maxDist + 1;
    for (int i = 0; i < enemyCount && i < MAX_ENEMIES; i++) {
        if (enemies[i].alive == 1) {
            int d = abs(enemies[i].x - px) + abs(enemies[i].y - py);
            if (d <= maxDist && d < bestDist) {
                bestDist = d;
                bestIdx = i;
            }
        }
    }
    return bestIdx;
}

int main(void) {
    srand((unsigned int)time(NULL));

    char map[DUNGEON_H][DUNGEON_W + 1];
    char saveMap[ROWS][COLS];
    int level = 1;
    int px = 1, py = 1;

    if (!loadLevel(map, level, &px, &py)) {
        return 1;
    }

    Player player;
    initPlayerProgression(&player, "Explorer");
    player.x = px;
    player.y = py;

    Item sword = {"Iron Sword", ITEM_WEAPON, {.weaponDamage = 14}, 0};
    addItem(&player, sword);
    equipWeapon(&player, 0);

    Enemy enemies[MAX_ENEMIES];
    int enemyCount = 0;
    createEnemies(enemies, &enemyCount, level);

    char statusMsg[256] = "Equipped Iron Sword (DMG +14).";
    char input[16];

    while (player.hp > 0) {
        clearScreen();
        if (statusMsg[0] != '\0') {
            printf("%s\n", statusMsg);
        }
        printf("\n=== FLOOR %d/%d ===\n", level, MAX_LEVELS);
        printf("HP: %d/%d | STM: %d/%d | ATK: %d (+%d) | DEF: %d | LV.%d (%d/%d XP) | Score: %d\n",
               player.hp, player.maxHp, player.stamina, player.maxStamina,
               player.baseAttack, getEquippedWeaponDamage(&player), player.defense,
               player.level, player.xp, player.xpToNextLevel, player.score);

        setLevelTheme(level);
        drawMapWithEnemies(map, enemies, enemyCount, player.x, player.y);
        printLegend();
        printf("Commands: [w/a/s/d] move | [r] rest | [f] attack | [i] inv | [k] save | [l] load | [g] graphics | [q] quit\n> ");
        fflush(stdout);

        if (scanf("%15s", input) != 1) break;
        char cmd = input[0];
        statusMsg[0] = '\0';

        if (cmd == 'g' || cmd == 'G') {
#ifdef _WIN32
            if (!isGraphicsMode())
                system("chcp 65001 > nul");   /* switch the console to UTF-8 */
#endif
            setGraphicsMode(!isGraphicsMode());
            snprintf(statusMsg, sizeof(statusMsg), "%s",
                     isGraphicsMode() ? "Graphics mode on." : "Graphics mode off.");
            continue;
        }
        if (cmd == 'q' || cmd == 'Q') {
            appendHighScore("scores.txt", &player, level, "QUIT");
            break;
        }
        if (cmd == 'r' || cmd == 'R') {
            int gained = restPlayer(&player.stamina, player.maxStamina, 10);
            snprintf(statusMsg, sizeof(statusMsg), "Recovered %d stamina.", gained);
            continue;
        }
        if (cmd == 'i' || cmd == 'I') {
            clearScreen();
            displayInventory(&player);
            printf("Use item index (-1 to cancel): ");
            fflush(stdout);
            int idx = -1;
            if (scanf("%d", &idx) == 1 && idx >= 0) {
                useItem(&player, idx);
            } else {
                flushLine();
            }
            continue;
        }
        if (cmd == 'k' || cmd == 'K') {
            player.x = px;
            player.y = py;
            syncSaveMap(saveMap, map);
            saveGame("savegame.dat", &player, saveMap, enemies, enemyCount, level);
            snprintf(statusMsg, sizeof(statusMsg), "Game saved.");
            continue;
        }
        if (cmd == 'l' || cmd == 'L') {
            if (loadGame("savegame.dat", &player, saveMap, enemies, &enemyCount, &level)) {
                applyLoadedMap(map, saveMap);
                px = player.x;
                py = player.y;
                snprintf(statusMsg, sizeof(statusMsg), "Game loaded.");
            }
            continue;
        }
        if (cmd == 'f' || cmd == 'F') {
            int target = findNearestEnemy(enemies, enemyCount, px, py, 2);
            if (target == -1) {
                snprintf(statusMsg, sizeof(statusMsg), "No enemy within range 2.");
                continue;
            }
            int dmg = player.baseAttack + getEquippedWeaponDamage(&player);
            playerAttack(enemies, enemyCount, target, dmg);
            if (enemies[target].alive == 0) {
                gainXP(&player, xpForEnemy(enemies[target].name));
                snprintf(statusMsg, sizeof(statusMsg), "Defeated %s!", enemies[target].name);
            } else {
                int oldHp = player.hp;
                enemyAttack(enemies, enemyCount, target, &player.hp, player.defense);
                snprintf(statusMsg, sizeof(statusMsg), "Exchanged blows with %s (HP %d -> %d).",
                         enemies[target].name, oldHp, player.hp);
            }
            continue;
        }

        MoveResult res = movePlayer(map, &px, &py, &player.stamina, cmd);
        player.x = px;
        player.y = py;

        /* Tell the player why a move did not happen */
        if (res == MOVE_INVALID_KEY || res == MOVE_OUT_OF_MAP ||
            res == MOVE_WALL || res == MOVE_TOO_TIRED) {
            snprintf(statusMsg, sizeof(statusMsg), "%s", getMoveMessage(res));
            continue;
        }

        if (res == MOVE_TREASURE) {
            Item gold = {"Dungeon Treasure", ITEM_TREASURE, {.goldValue = 25}, 0};
            addItem(&player, gold);
            gainXP(&player, 10);
            snprintf(statusMsg, sizeof(statusMsg), "Collected treasure (+25 score, +10 XP).");
        } else if (res == MOVE_ITEM) {
            Item potion = {"Health Potion", ITEM_POTION, {.potionHeal = 30}, 0};
            addItem(&player, potion);
            snprintf(statusMsg, sizeof(statusMsg), "Picked up Health Potion.");
        } else if (res == MOVE_STAIRS) {
            if (level >= MAX_LEVELS) {
                clearScreen();
                printf("You cleared all floors and escaped!\n");
                appendHighScore("scores.txt", &player, level, "VICTORY");
                break;
            }
            level++;
            if (!loadLevel(map, level, &px, &py)) return 1;
            player.x = px;
            player.y = py;
            createEnemies(enemies, &enemyCount, level);
            snprintf(statusMsg, sizeof(statusMsg), "Descending to Floor %d...", level);
            continue;
        }

        if (res == MOVE_OK || res == MOVE_TREASURE || res == MOVE_ITEM) {
            moveEnemies(enemies, enemyCount, px, py, map);
            int attacker = findNearestEnemy(enemies, enemyCount, px, py, 1);
            if (attacker != -1) {
                int oldHp = player.hp;
                enemyAttack(enemies, enemyCount, attacker, &player.hp, player.defense);
                snprintf(statusMsg, sizeof(statusMsg), "%s attacked you (HP %d -> %d).",
                         enemies[attacker].name, oldHp, player.hp);
            }
        }
    }

    if (player.hp <= 0) {
        clearScreen();
        printf("\nYou were defeated on Floor %d!\n", level);
        appendHighScore("scores.txt", &player, level, "DEFEAT");
    }

    return 0;
}