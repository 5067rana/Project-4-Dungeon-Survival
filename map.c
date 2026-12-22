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
#define COLOR_GOLD   "\x1b[93m"     /* yellow         */
#define COLOR_ITEM   "\x1b[95m"     /* magenta        */
#define COLOR_STAIRS "\x1b[96m"     /* cyan           */
#define COLOR_PLAYER "\x1b[1;92m"   /* bold green     */
#define COLOR_ENEMY  "\x1b[91m"     /* red            */
#define GLYPH_FLAME  "\xF0\x9F\x94\xA5"   /* fire: the dragon's breath */

/* One look for each floor. Colours are used in both views; the pictures and
   the background colour are used in graphics mode. */
typedef struct {
    const char *name;        /* area name shown above the legend              */
    const char *wallColor;   /* colour of walls                               */
    const char *wallGlyph;   /* wall picture in graphics mode (2 columns)     */
    const char *floorColor;  /* colour of floor tiles                         */
    const char *floorBg;     /* background colour of every tile (graphics)    */
    const char *floorGlyph;  /* floor picture in graphics mode (2 columns)    */
} Theme;

static const Theme themes[3] = {
    /* floor 1: forest - brown trunks on dark grass */
    { "Forest", "\x1b[38;5;94m", "\xE2\x96\x88\xE2\x96\x88", "\x1b[2;32m", "\x1b[48;5;22m", "  " },
    /* floor 2: sky - white clouds on a blue sky */
    { "Sky", "\x1b[97m", "\xE2\x96\x88\xE2\x96\x88", "\x1b[96m", "\x1b[48;5;75m", "  " },
    /* floor 3: lava - dark rock on glowing lava */
    { "Lava", "\x1b[90m", "\xE2\x96\x88\xE2\x96\x88", "\x1b[38;5;208m", "\x1b[48;5;52m", "~~" }
};

static int currentLevel = 1;   /* floor being drawn, set by setLevelTheme() */
static int graphicsMode = 0;   /* 0 = plain ASCII, 1 = blocks and pictures  */

void setLevelTheme(int level)
{
    currentLevel = level;
}

void setGraphicsMode(int on)
{
    graphicsMode = on;
}

int isGraphicsMode(void)
{
    return graphicsMode;
}

/* Theme of the floor being drawn (floor 1 if the number is out of range). */
static const Theme *theme(void)
{
    int index = currentLevel - 1;

    if (index < 0 || index > 2)
        index = 0;
    return &themes[index];
}

/* Returns the colour code for a map character (enemy letters are red). */
static const char *tileColor(char tile)
{
    if (tile == TILE_WALL)     return theme()->wallColor;
    if (tile == TILE_FLOOR)    return theme()->floorColor;
    if (tile == TILE_TREASURE) return COLOR_GOLD;
    if (tile == TILE_ITEM)     return COLOR_ITEM;
    if (tile == TILE_STAIRS)   return COLOR_STAIRS;
    if (tile >= 'A' && tile <= 'Z') return COLOR_ENEMY;
    return COLOR_RESET;
}

/* Returns the picture for a tile in graphics mode. Every picture is two
   terminal columns wide. The bytes are UTF-8, written as hex escapes so the
   source file does not depend on its own encoding. */
static const char *tileGlyph(char tile)
{
    switch (tile) {
        case TILE_WALL:     return theme()->wallGlyph;
        case TILE_FLOOR:    return theme()->floorGlyph;
        case TILE_TREASURE: return "\xF0\x9F\x92\xB0";           /* money bag            */
        case TILE_ITEM:     return "\xF0\x9F\xA7\xAA";           /* potion               */
        case TILE_STAIRS:   return "\xF0\x9F\x9A\xAA";           /* door                 */
        case '@':           return "\xF0\x9F\xA7\x8D";           /* player: standing person */
        case 'G':           return "\xF0\x9F\x91\xBA";           /* Goblin               */
        case 'S':           return "\xF0\x9F\x92\x80";           /* Skeleton: skull      */
        case 'O':           return "\xF0\x9F\x91\xB9";           /* Orc: ogre            */
        case 'D':           return "\xF0\x9F\x90\x89";           /* Dungeon Boss: dragon */
        default:            return "  ";
    }
}

void printLegend(void)
{
    printf("Area: %s (floor %d)\n", theme()->name, currentLevel);
    if (graphicsMode)
        printf("Legend: %s = You | %s = Treasure | %s = Item | %s = Stairs | "
               "%s Goblin %s Skeleton %s Orc %s%s Boss\n",
               tileGlyph('@'), tileGlyph(TILE_TREASURE), tileGlyph(TILE_ITEM),
               tileGlyph(TILE_STAIRS), tileGlyph('G'), tileGlyph('S'),
               tileGlyph('O'), tileGlyph('D'), GLYPH_FLAME);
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
                printf("%s%s%s%s", theme()->floorBg, color, tileGlyph(tile), COLOR_RESET);
            else
                printf("%s%c", color, tile);

            /* The Dungeon Boss is drawn two tiles wide: the dragon breathes fire
               onto the free floor tile to its right (display only). */
            if (graphicsMode && tile == 'D' && col + 1 < DUNGEON_W &&
                map[row][col + 1] == TILE_FLOOR && !(row == py && col + 1 == px)) {
                printf("%s%s%s", theme()->floorBg, GLYPH_FLAME, COLOR_RESET);
                col++;
            }
        }
        printf("%s\n", COLOR_RESET);
    }
}
