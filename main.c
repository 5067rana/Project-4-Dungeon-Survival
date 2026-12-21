#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#ifdef _WIN32
#include <conio.h>
#include <stdint.h>
#include <process.h>
#include <windows.h>
#endif
#include "map.h"
#include "movement.h"
#include "game.h"
#ifndef MAX_INVENTORY
#define MAX_INVENTORY 9
#endif

#include "enemy.h"

typedef struct {
    int active;
    int isCrit;
    int x;
    int y;
    double remainingSec;
} AttackFx;

#define LOG_LINES 5
#define LOG_LEN   96
static char combatLog[LOG_LINES][LOG_LEN];

static void pushLog(const char *msg) {
    for (int i = 0; i < LOG_LINES - 1; i++) {
        strncpy(combatLog[i], combatLog[i + 1], LOG_LEN - 1);
        combatLog[i][LOG_LEN - 1] = '\0';
    }
    strncpy(combatLog[LOG_LINES - 1], msg, LOG_LEN - 1);
    combatLog[LOG_LINES - 1][LOG_LEN - 1] = '\0';
}

typedef struct {
    int kind;
} SfxJob;

static int soundEnabled = 1;

#ifdef _WIN32
static HANDLE sfxQueueSem = NULL;
static CRITICAL_SECTION sfxLock;
static SfxJob sfxQueue[32];
static int sfxHead = 0;
static int sfxTail = 0;
static volatile int sfxRunning = 0;

static unsigned __stdcall sfxWorker(void *arg) {
    (void)arg;
    while (sfxRunning) {
        DWORD waitRes = WaitForSingleObject(sfxQueueSem, 100);
        if (!sfxRunning) break;
        if (waitRes != WAIT_OBJECT_0) continue;

        int kind = 0;
        EnterCriticalSection(&sfxLock);
        if (sfxHead != sfxTail) {
            kind = sfxQueue[sfxHead].kind;
            sfxHead = (sfxHead + 1) % 32;
        }
        LeaveCriticalSection(&sfxLock);

        if (kind == 1) {
            /* Slash: quick rising swipe */
            Beep(420, 25); Beep(680, 30);
        } else if (kind == 2) {
            /* Crit: bright double chime */
            Beep(880, 30); Beep(1320, 55);
        } else if (kind == 3) {
            /* Player hurt: low thud */
            Beep(190, 65); Beep(140, 75);
        } else if (kind == 4) {
            /* Enemy defeated: victory blip */
            Beep(523, 35); Beep(659, 35); Beep(784, 70);
        }
    }
    return 0;
}

static void initSfxThread(void) {
    if (sfxRunning) return;
    InitializeCriticalSection(&sfxLock);
    sfxQueueSem = CreateSemaphoreA(NULL, 0, 32, NULL);
    sfxRunning = 1;
    uintptr_t th = _beginthreadex(NULL, 0, sfxWorker, NULL, 0, NULL);
    if (th) CloseHandle((HANDLE)th);
}

static void shutdownSfxThread(void) {
    if (!sfxRunning) return;
    sfxRunning = 0;
    if (sfxQueueSem) ReleaseSemaphore(sfxQueueSem, 1, NULL);
    Sleep(120);
    if (sfxQueueSem) {
        CloseHandle(sfxQueueSem);
        sfxQueueSem = NULL;
    }
    DeleteCriticalSection(&sfxLock);
}
#endif

static void playSfx(int kind) {
    if (!soundEnabled) return;
#ifdef _WIN32
    if (!sfxRunning) return;
    EnterCriticalSection(&sfxLock);
    int next = (sfxTail + 1) % 32;
    if (next != sfxHead) {
        sfxQueue[sfxTail].kind = kind;
        sfxTail = next;
        ReleaseSemaphore(sfxQueueSem, 1, NULL);
    }
    LeaveCriticalSection(&sfxLock);
#else
    (void)kind;
#endif
}

static void sleepMs(int ms) {
#ifdef _WIN32
    Sleep((DWORD)ms);
#else
    (void)ms;
#endif
}

static void moveCursorHome(void) {
    printf("\x1b[H");
}
static void hideCursor(void) { printf("\x1b[?25l"); fflush(stdout); }
static void showCursor(void) { printf("\x1b[?25h"); fflush(stdout); }
static void clearToEnd(void) { printf("\x1b[J"); fflush(stdout); }

static double nowSeconds(void) {
#ifdef _WIN32
    static LARGE_INTEGER freq = {0};
    LARGE_INTEGER counter;
    if (freq.QuadPart == 0) QueryPerformanceFrequency(&freq);
    QueryPerformanceCounter(&counter);
    return (double)counter.QuadPart / (double)freq.QuadPart;
#else
    return (double)clock() / (double)CLOCKS_PER_SEC;
#endif
}

static void clearScreen(void) {
#ifdef _WIN32
    system("cls");
#else
    system("clear");
#endif
    fflush(stdout);
}

static void drawMapWithEnemiesAndFx(const char map[DUNGEON_H][DUNGEON_W + 1],
                                    const Enemy enemies[], int enemyCount,
                                    int px, int py, const AttackFx *fx) {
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
    if (fx != NULL && fx->active &&
        fx->y >= 0 && fx->y < DUNGEON_H &&
        fx->x >= 0 && fx->x < DUNGEON_W) {
        display[fx->y][fx->x] = fx->isCrit ? '*' : '!';
    }
    drawMap(display, px, py);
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

static void drawStyledPanelLine(const char *bgCode, const char *text) {
    printf("\x1b[K%s%s\x1b[0m\n", bgCode, text);
}

static void getFloorBgCodes(int level, const char **wallBg, const char **floorBg, const char **hudBg) {
    if (level == 1) {
        *wallBg  = "\x1b[48;5;238;38;5;244m";  /* Slate stone walls */
        *floorBg = "\x1b[48;5;233;38;5;237m";  /* Dark cavern floor */
        *hudBg   = "\x1b[48;5;17;97m";         /* Deep navy HUD bar */
    } else if (level == 2) {
        *wallBg  = "\x1b[48;5;52;38;5;167m";   /* Brick catacombs */
        *floorBg = "\x1b[48;5;233;38;5;95m";
        *hudBg   = "\x1b[48;5;52;97m";         /* Crimson HUD bar */
    } else {
        *wallBg  = "\x1b[48;5;23;38;5;73m";    /* Mossy sanctum */
        *floorBg = "\x1b[48;5;232;38;5;29m";
        *hudBg   = "\x1b[48;5;22;97m";         /* Emerald HUD bar */
    }
}

static void renderFrame(const Player *player,
                        const char map[DUNGEON_H][DUNGEON_W + 1],
                        const Enemy enemies[], int enemyCount,
                        int level, const char *statusMsg,
                        const AttackFx *fx, double fps, int invOpen) {
    const char *wallBg, *floorBg, *hudBg;
    getFloorBgCodes(level, &wallBg, &floorBg, &hudBg);
    (void)wallBg; (void)floorBg;

    moveCursorHome();
    char buf[192];

    snprintf(buf, sizeof(buf), " %-76s", statusMsg[0] != '\0' ? statusMsg : "Ready.");
    drawStyledPanelLine(hudBg, buf);

    snprintf(buf, sizeof(buf), " === FLOOR %d/%d ===   |   FPS: %.1f                                          ", level, MAX_LEVELS, fps);
    drawStyledPanelLine("\x1b[48;5;235;97m", buf);

    snprintf(buf, sizeof(buf), " HP: %d/%d | STM: %d/%d | ATK: %d(+%d) | DEF: %d | LV.%d (%d/%d XP) | Score: %d ",
             player->hp, player->maxHp, player->stamina, player->maxStamina,
             player->baseAttack, getEquippedWeaponDamage(player), player->defense,
             player->level, player->xp, player->xpToNextLevel, player->score);
    drawStyledPanelLine("\x1b[48;5;234;38;5;223m", buf);

    if (invOpen) {
        drawStyledPanelLine("\x1b[48;5;236;93m", " --- INVENTORY (Press 1-9 to use/equip, X or Esc to close) ---               ");
        int shown = 0;
        for (int i = 0; i < MAX_INVENTORY && shown < 9; i++) {
            const Item *it = &player->inventory[i];
            if (it->name[0] == '\0') continue;
            const char *tag = (it->type == ITEM_WEAPON) ? "[WPN]" :
                              (it->type == ITEM_POTION) ? "[POT]" : "[TRS]";
            snprintf(buf, sizeof(buf), "   %d. %s %-60s", shown + 1, tag, it->name);
            drawStyledPanelLine("\x1b[48;5;233;97m", buf);
            shown++;
        }
        if (shown == 0) {
            drawStyledPanelLine("\x1b[48;5;233;90m", "   (Empty)                                                                    ");
        }
        drawStyledPanelLine("\x1b[48;5;236;93m", " ---------------------------------------------------------------------------- ");
    } else {
        setLevelTheme(level);
        drawMapWithEnemiesAndFx(map, enemies, enemyCount, player->x, player->y, fx);
        printLegend();
        if (fx != NULL && fx->active) {
            printf("\x1b[K\x1b[1;%dm  >>> %s <<<  \x1b[0m\n",
                   fx->isCrit ? 93 : 91, fx->isCrit ? "CRITICAL HIT!" : "SLASH!");
        } else {
            printf("\x1b[K\n");
        }
    }

    drawStyledPanelLine("\x1b[48;5;235;38;5;152m", " [w/a/s/d] move | [f] atk | [h] heal | [r] rest | [i] inv | [k/l] save/load | [g] gfx | [m] sfx | [q] quit ");
    printf("\x1b[K> ");
    clearToEnd();
    fflush(stdout);
}
typedef enum {
    MENU_ACTION_NEW_GAME = 0,
    MENU_ACTION_LOAD_GAME,
    MENU_ACTION_QUIT
} MenuAction;

static int hasSaveFile(const char *path) {
    FILE *fp = fopen(path, "rb");
    if (!fp) return 0;
    fclose(fp);
    return 1;
}

#define FRAME_COLS 80

static void drawMenuBoxLine(const char *borderAnsi, const char *fillAnsi,
                            const char *text, int isHighlight) {
    int innerWidth = FRAME_COLS - 2;
    int len = (int)strlen(text);
    if (len > innerWidth) len = innerWidth;
    int leftPad = (innerWidth - len) / 2;
    int rightPad = innerWidth - len - leftPad;

    printf("\x1b[K%s|\x1b[0m", borderAnsi);
    if (isHighlight) {
        printf("\x1b[48;5;214;38;5;16;1m%*s%.*s%*s\x1b[0m",
               leftPad, "", len, text, rightPad, "");
    } else {
        printf("%s%*s%.*s%*s\x1b[0m",
               fillAnsi, leftPad, "", len, text, rightPad, "");
    }
    printf("%s|\x1b[0m\n", borderAnsi);
}

static MenuAction showGraphicalMenu(const char *savePath) {
    const char *border = "\x1b[48;5;235;38;5;213;1m";
    const char *fill   = "\x1b[48;5;234;38;5;252m";
    const char *accent = "\x1b[48;5;53;38;5;225;1m";
    int selected = 0;
    int saveExists = hasSaveFile(savePath);
    char status[FRAME_COLS] = "Use W/S or Up/Down to select, Enter to confirm.";

    for (;;) {
        printf("\x1b[H");
        printf("\x1b[K%s+%.*s+\x1b[0m\n", border, FRAME_COLS - 2,
               "------------------------------------------------------------------------------");
        drawMenuBoxLine(border, accent, "DUNGEON SURVIVAL", 0);
        drawMenuBoxLine(border, fill,   "Procedural ANSI Roguelike", 0);
        printf("\x1b[K%s+%.*s+\x1b[0m\n", border, FRAME_COLS - 2,
               "------------------------------------------------------------------------------");

        for (int i = 0; i < 6; i++) {
            drawMenuBoxLine(border, fill, "", 0);
        }

        const char *labels[3] = {
            "[  NEW GAME   ]",
            saveExists ? "[  LOAD GAME  ]" : "[  LOAD GAME (NO SAVE)  ]",
            "[  QUIT       ]"
        };

        for (int i = 0; i < 3; i++) {
            drawMenuBoxLine(border, fill, labels[i], i == selected);
            drawMenuBoxLine(border, fill, "", 0);
        }

        for (int i = 0; i < 5; i++) {
            drawMenuBoxLine(border, fill, "", 0);
        }

        drawMenuBoxLine(border, "\x1b[48;5;236;38;5;116m", status, 0);
        printf("\x1b[K%s+%.*s+\x1b[0m\n", border, FRAME_COLS - 2,
               "------------------------------------------------------------------------------");
        printf("\x1b[J");
        fflush(stdout);

        int ch = _getch(); /* MinGW / Windows console input without Enter */
        if (ch == 0 || ch == 224) {
            int ext = _getch();
            if (ext == 72) selected = (selected + 2) % 3; /* Up arrow */
            if (ext == 80) selected = (selected + 1) % 3; /* Down arrow */
        } else if (ch == 'w' || ch == 'W') {
            selected = (selected + 2) % 3;
        } else if (ch == 's' || ch == 'S') {
            selected = (selected + 1) % 3;
        } else if (ch == '1') {
            return MENU_ACTION_NEW_GAME;
        } else if (ch == '2') {
            selected = 1;
            ch = '\r';
        } else if (ch == '3' || ch == 'q' || ch == 'Q') {
            return MENU_ACTION_QUIT;
        }

        if (ch == '\r' || ch == '\n') {
            if (selected == 0) return MENU_ACTION_NEW_GAME;
            if (selected == 1) {
                if (saveExists) return MENU_ACTION_LOAD_GAME;
                snprintf(status, sizeof(status), "No save file found at %s", savePath);
            }
            if (selected == 2) return MENU_ACTION_QUIT;
        }
    }
}
int main(void) {
    srand((unsigned int)time(NULL));
#ifdef _WIN32
    initSfxThread();
#endif

    char map[DUNGEON_H][DUNGEON_W + 1];
    char saveMap[ROWS][COLS];
    int level = 1;
    int px = 1, py = 1;

    if (!loadLevel(map, level, &px, &py)) {
showCursor();
#ifdef _WIN32
        shutdownSfxThread();
#endif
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
    AttackFx fx = {0};

    const double frameDuration = 1.0 / 60.0;
    double lastTime = nowSeconds();
    double accumulator = 0.0;
    double fpsTimer = 0.0;
    int fpsFrames = 0;
    double currentFps = 60.0;
    double statusHoldSec = 0.0;
    int needsRedraw = 1;
    int invOpen = 0;
    pushLog("Entered Floor 1. Good luck!");
    const char *savePath = "savegame.dat"; /* match your member3.c save filename */
    hideCursor();
    MenuAction choice = showGraphicalMenu(savePath);

    if (choice == MENU_ACTION_QUIT) {
        showCursor();
#ifdef _WIN32
        shutdownSfxThread();
#endif
        return 0;
    }

    if (choice == MENU_ACTION_LOAD_GAME) {
        /* Replace with your actual member3.c load call + map/enemy sync */
        snprintf(statusMsg, sizeof(statusMsg), "Loaded saved run.");
        pushLog(statusMsg);
    } else {
        snprintf(statusMsg, sizeof(statusMsg), "Entered Floor 1. Good luck!");
    }
    int running = 1;

    hideCursor();
    clearScreen();
    int prevLevel = player.level;

    while (running && player.hp > 0) {
        double currentTime = nowSeconds();
        double dt = currentTime - lastTime;
        lastTime = currentTime;
        if (dt > 0.25) dt = 0.25;
        accumulator += dt;
        fpsTimer += dt;
        if (fpsTimer >= 0.5) {
            currentFps = (double)fpsFrames / fpsTimer;
            fpsFrames = 0;
            fpsTimer = 0.0;
        }

#ifdef _WIN32
        while (_kbhit()) {
            char cmd = (char)_getch();
            /* keep previous statusMsg until replaced or timer expires */
            needsRedraw = 1;

                        if (invOpen) {
                if (cmd == 'x' || cmd == 'X' || cmd == 'i' || cmd == 'I' || cmd == 27) {
                    invOpen = 0;
                    clearScreen();
                } else if (cmd >= '1' && cmd <= '9') {
                    int idx = cmd - '1';
                    if (idx < MAX_INVENTORY && player.inventory[idx].name[0] != '\0') {
                        char nameBuf[64];
                        strncpy(nameBuf, player.inventory[idx].name, sizeof(nameBuf) - 1);
                        nameBuf[sizeof(nameBuf) - 1] = '\0';
                        useItem(&player, idx);
                        snprintf(statusMsg, sizeof(statusMsg), "Used %s.", nameBuf);
                        pushLog(statusMsg);
                    }
                    invOpen = 0;
                    clearScreen();
                }
                continue;
            }

            if (cmd == 'h' || cmd == 'H') {
                int used = 0;
                for (int i = 0; i < MAX_INVENTORY; i++) {
                    if (player.inventory[i].type == ITEM_POTION) {
                        useItem(&player, i);
                        snprintf(statusMsg, sizeof(statusMsg), "Quick-healed! HP %d/%d.", player.hp, player.maxHp);
                        pushLog(statusMsg);
                        used = 1;
                        break;
                    }
                }
                if (!used) {
                    snprintf(statusMsg, sizeof(statusMsg), "No Health Potions left.");
                    pushLog(statusMsg);
                }
                continue;
            }

            if (cmd == 'm' || cmd == 'M') {
                soundEnabled = !soundEnabled;
                snprintf(statusMsg, sizeof(statusMsg), "Sound %s.", soundEnabled ? "on" : "off");
            } else if (cmd == 'g' || cmd == 'G') {
                if (!isGraphicsMode())
                    system("chcp 65001 > nul");
                setGraphicsMode(!isGraphicsMode());
                clearScreen();
                snprintf(statusMsg, sizeof(statusMsg), "%s",
                         isGraphicsMode() ? "Graphics mode on." : "Graphics mode off.");
            } else if (cmd == 'q' || cmd == 'Q') {
                appendHighScore("scores.txt", &player, level, "QUIT");
                running = 0;
                break;
            } else if (cmd == 'r' || cmd == 'R') {
                int gained = restPlayer(&player.stamina, player.maxStamina, 10);
                snprintf(statusMsg, sizeof(statusMsg), "Recovered %d stamina.", gained);
            } else if (cmd == 'i' || cmd == 'I') {
                invOpen = 1;
                clearScreen();
            } else if (cmd == 'k' || cmd == 'K') {
                player.x = px;
                player.y = py;
                syncSaveMap(saveMap, map);
                saveGame("savegame.dat", &player, saveMap, enemies, enemyCount, level);
                snprintf(statusMsg, sizeof(statusMsg), "Game saved.");
            } else if (cmd == 'l' || cmd == 'L') {
                if (loadGame("savegame.dat", &player, saveMap, enemies, &enemyCount, &level)) {
                    applyLoadedMap(map, saveMap);
                    px = player.x;
                    py = player.y;
                    clearScreen();
                    snprintf(statusMsg, sizeof(statusMsg), "Game loaded.");
                }
            } else if (cmd == 'f' || cmd == 'F') {
                int target = findNearestEnemy(enemies, enemyCount, px, py, 2);
                if (target == -1) {
                    snprintf(statusMsg, sizeof(statusMsg), "No enemy within range 2.");
                } else {
                    int dmg = player.baseAttack + getEquippedWeaponDamage(&player);
                    int prevHp = enemies[target].health;
                    int tx = enemies[target].x;
                    int ty = enemies[target].y;
                    const char *tName = enemies[target].name;

                    playerAttack(enemies, enemyCount, target, dmg);
                    int dealt = prevHp - enemies[target].health;
                    int isCrit = (dealt >= (dmg * 2 - 8) && dmg > 0) ? 1 : 0;

                    fx.active = 1;
                    fx.isCrit = isCrit;
                    fx.x = tx;
                    fx.y = ty;
                    fx.remainingSec = 0.65;

                    playSfx(enemies[target].alive == 0 ? 4 : (isCrit ? 2 : 1));

                    if (enemies[target].alive == 0) {
                        gainXP(&player, xpForEnemy(tName));
                        snprintf(statusMsg, sizeof(statusMsg), "%s %s for %d! Defeated!", isCrit ? "CRIT" : "Hit", tName, dealt);
                        pushLog(statusMsg);
                    } else {
                        int oldHp = player.hp;
                        enemyAttack(enemies, enemyCount, target, &player.hp, player.defense);
                        if (player.hp < oldHp) {
                            playSfx(3);
                        }
                        snprintf(statusMsg, sizeof(statusMsg), "%s %s for %d | Took %d dmg (HP %d/%d).", isCrit ? "CRIT" : "Hit", tName, dealt, oldHp - player.hp, player.hp, player.maxHp);
                        pushLog(statusMsg);
                    }
                }
            } else {
                MoveResult res = movePlayer(map, &px, &py, &player.stamina, cmd);
                player.x = px;
                player.y = py;

                if (res == MOVE_INVALID_KEY || res == MOVE_OUT_OF_MAP ||
                    res == MOVE_WALL || res == MOVE_TOO_TIRED) {
                    snprintf(statusMsg, sizeof(statusMsg), "%s", getMoveMessage(res));
                } else if (res == MOVE_TREASURE) {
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
                        running = 0;
                        break;
                    } else {
                        level++;
                        if (!loadLevel(map, level, &px, &py)) {
showCursor();
#ifdef _WIN32
                            shutdownSfxThread();
#endif
                            return 1;
                        }
                        player.x = px;
                        player.y = py;
                        createEnemies(enemies, &enemyCount, level);
                        clearScreen();
                        snprintf(statusMsg, sizeof(statusMsg), "Descending to Floor %d...", level);
                    }
                }

                if (running && (res == MOVE_OK || res == MOVE_TREASURE || res == MOVE_ITEM)) {
                    moveEnemies(enemies, enemyCount, px, py, map);
                    int attacker = findNearestEnemy(enemies, enemyCount, px, py, 1);
                    if (attacker != -1) {
                        int oldHp = player.hp;
                        enemyAttack(enemies, enemyCount, attacker, &player.hp, player.defense);
                        if (player.hp < oldHp) {
                            playSfx(3);
                        }
                        snprintf(statusMsg, sizeof(statusMsg), "%s hit you for %d dmg (HP %d/%d).", enemies[attacker].name, oldHp - player.hp, player.hp, player.maxHp);
                        pushLog(statusMsg);
                    }
                }
            }
        }
#endif

        while (accumulator >= frameDuration) {
            if (statusHoldSec > 0.0) {
                statusHoldSec -= frameDuration;
                if (statusHoldSec <= 0.0) { statusHoldSec = 0.0; }
            }
            if (fx.active) {
                fx.remainingSec -= frameDuration;
                if (fx.remainingSec <= 0.0) {
                    fx.active = 0;
                }
                needsRedraw = 1;
            }
            accumulator -= frameDuration;
        }

        if (running && player.hp > 0 && needsRedraw) {
            renderFrame(&player, map, enemies, enemyCount, level, statusMsg, &fx, currentFps, invOpen);
            fpsFrames++;
            needsRedraw = 0;
        }
        if (player.level != prevLevel) {
            prevLevel = player.level;
            snprintf(statusMsg, sizeof(statusMsg), "LEVEL UP! Reached LV.%d (HP %d/%d, ATK %d, DEF %d)",
                     player.level, player.hp, player.maxHp, player.baseAttack, player.defense);
            pushLog(statusMsg);
            statusHoldSec = 2.5;
            clearScreen();
            needsRedraw = 1;
        }

        sleepMs(1);
    }

    if (player.hp <= 0) {
        clearScreen();
        printf("\nYou were defeated on Floor %d!\n", level);
        appendHighScore("scores.txt", &player, level, "DEFEAT");
    }

showCursor();
#ifdef _WIN32
    shutdownSfxThread();
#endif
    return 0;
}
