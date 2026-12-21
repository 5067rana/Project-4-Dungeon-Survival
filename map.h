#ifndef MAP_H
#define MAP_H

/* Member 1: dungeon map handling */

#define DUNGEON_W  40   /* columns in a level */
#define DUNGEON_H  20   /* rows in a level    */
#define MAX_LEVELS 3

/* Tile symbols used in the level files */
#define TILE_WALL     '#'
#define TILE_FLOOR    '.'
#define TILE_TREASURE '$'
#define TILE_ITEM     '!'
#define TILE_STAIRS   '>'
#define TILE_START    '@'

/* Loads "levelN.txt" into map. Finds the '@' start tile, stores its
   position in *startX / *startY and turns it into a floor tile.
   Returns 1 on success, 0 on failure. */
int loadLevel(char map[DUNGEON_H][DUNGEON_W + 1], int levelNumber,
              int *startX, int *startY);

/* Prints the map with the player drawn as '@' at (px, py). */
void drawMap(char map[DUNGEON_H][DUNGEON_W + 1], int px, int py);

/* Graphics mode draws tiles as blocks and pictures (needs a UTF-8 terminal). */
void setGraphicsMode(int on);
int isGraphicsMode(void);
void printLegend(void);

/* Chooses the wall colour for a floor: 1 blue, 2 green, 3 pink. */
void setLevelTheme(int level);

#endif
