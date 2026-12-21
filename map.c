#include <stdio.h>
#include <string.h>
#include "map.h"

int loadLevel(char map[DUNGEON_H][DUNGEON_W + 1], int levelNumber,
              int *startX, int *startY)
{
    char filename[32];
    char line[DUNGEON_W + 8];
    FILE *fp;
    int row, col, foundStart = 0;

    if (levelNumber < 1 || levelNumber > MAX_LEVELS) {
        printf("Error: invalid level number %d\n", levelNumber);
        return 0;
    }

    sprintf(filename, "level%d.txt", levelNumber);
    fp = fopen(filename, "r");
    if (fp == NULL) {
        printf("Error: cannot open %s\n", filename);
        return 0;
    }

    for (row = 0; row < DUNGEON_H; row++) {
        if (fgets(line, sizeof(line), fp) == NULL) {
            printf("Error: %s has fewer than %d rows\n", filename, DUNGEON_H);
            fclose(fp);
            return 0;
        }
        line[strcspn(line, "\r\n")] = '\0';   /* remove newline */

        if ((int)strlen(line) != DUNGEON_W) {
            printf("Error: row %d of %s must have %d characters\n",
                   row + 1, filename, DUNGEON_W);
            fclose(fp);
            return 0;
        }

        for (col = 0; col < DUNGEON_W; col++) {
            map[row][col] = line[col];
            if (line[col] == TILE_START) {
                *startX = col;
                *startY = row;
                map[row][col] = TILE_FLOOR;
                foundStart = 1;
            }
        }
        map[row][DUNGEON_W] = '\0';
    }
    fclose(fp);

    if (!foundStart) {
        printf("Error: %s has no start tile '@'\n", filename);
        return 0;
    }
    return 1;
}

/* ANSI colour codes used when drawing the dungeon */
#define COLOR_RESET  "\x1b[0m"
#define COLOR_WALL   "\x1b[94m"     /* blue           */
#define COLOR_FLOOR  "\x1b[2;37m"   /* dim white      */
#define COLOR_GOLD   "\x1b[93m"     /* yellow         */
#define COLOR_ITEM   "\x1b[95m"     /* magenta        */
#define COLOR_STAIRS "\x1b[96m"     /* cyan           */
#define COLOR_PLAYER "\x1b[1;92m"   /* bold green     */
#define COLOR_ENEMY  "\x1b[91m"     /* red            */
#define COLOR_WALL_2 "\x1b[92m"     /* green (floor 2) */
#define COLOR_WALL_3 "\x1b[38;5;205m" /* pink (floor 3)  */

static int currentLevel = 1;   /* floor being drawn, set by setLevelTheme() */

void setLevelTheme(int level)
{
    currentLevel = level;
}

/* Wall colour for the current floor. */
static const char *wallColor(void)
{
    if (currentLevel == 2) return COLOR_WALL_2;
    if (currentLevel == 3) return COLOR_WALL_3;
    return COLOR_WALL;
}

/* Returns the colour code for a map character (enemy letters are red). */
static const char *tileColor(char tile)
{
    if (tile == TILE_WALL)     return wallColor();
    if (tile == TILE_FLOOR)    return COLOR_FLOOR;
    if (tile == TILE_TREASURE) return COLOR_GOLD;
    if (tile == TILE_ITEM)     return COLOR_ITEM;
    if (tile == TILE_STAIRS)   return COLOR_STAIRS;
    if (tile >= 'A' && tile <= 'Z') return COLOR_ENEMY;
    return COLOR_RESET;
}

static int graphicsMode = 0;   /* 0 = plain ASCII, 1 = blocks and pictures */

void setGraphicsMode(int on)
{
    graphicsMode = on;
}

int isGraphicsMode(void)
{
    return graphicsMode;
}

/* Returns the picture for a tile in graphics mode. Every picture is two
   terminal columns wide. The bytes are UTF-8, written as hex escapes so the
   source file does not depend on its own encoding. */
static const char *tileGlyph(char tile)
{
    switch (tile) {
        case TILE_WALL:     return "\xE2\x96\x88\xE2\x96\x88";   /* two full blocks */
        case TILE_TREASURE: return "\xF0\x9F\x92\xB0";           /* money bag       */
        case TILE_ITEM:     return "\xF0\x9F\xA7\xAA";           /* potion          */
        case TILE_STAIRS:   return "\xF0\x9F\x9A\xAA";           /* door            */
        case '@':           return "\xF0\x9F\xA7\x99";           /* player          */
        case 'G':           return "\xF0\x9F\x91\xBA";           /* Goblin          */
        case 'S':           return "\xF0\x9F\x92\x80";           /* Skeleton        */
        case 'O':           return "\xF0\x9F\x91\xB9";           /* Orc             */
        case 'D':           return "\xF0\x9F\x90\x89";           /* Dungeon Boss    */
        default:            return "  ";                         /* floor           */
    }
}

void printLegend(void)
{
    if (graphicsMode)
        printf("Legend: %s = Player | blue blocks = Wall | %s = Treasure | %s = Item | "
               "%s = Stairs | %s%s%s%s = Enemies\n",
               tileGlyph('@'), tileGlyph(TILE_TREASURE), tileGlyph(TILE_ITEM),
               tileGlyph(TILE_STAIRS), tileGlyph('G'), tileGlyph('S'),
               tileGlyph('O'), tileGlyph('D'));
    else
        printf("Legend: @ = Player | # = Wall | . = Floor | $ = Treasure | "
               "! = Item | > = Stairs | G/S/O/D = Enemies\n");
}

void drawMap(char map[DUNGEON_H][DUNGEON_W + 1], int px, int py)
{
    int row, col;
    const char *color;
    char tile;

    for (row = 0; row < DUNGEON_H; row++) {
        for (col = 0; col < DUNGEON_W; col++) {
            if (row == py && col == px) {
                tile = '@';
                color = COLOR_PLAYER;
            } else {
                tile = map[row][col];
                color = tileColor(tile);
            }
            if (graphicsMode)
                printf("%s%s", color, tileGlyph(tile));
            else
                printf("%s%c", color, tile);
        }
        printf("%s\n", COLOR_RESET);
    }
}
