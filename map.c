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

void drawMap(char map[DUNGEON_H][DUNGEON_W + 1], int px, int py)
{
    int row, col;

    for (row = 0; row < DUNGEON_H; row++) {
        for (col = 0; col < DUNGEON_W; col++) {
            if (row == py && col == px)
                putchar('@');
            else
                putchar(map[row][col]);
        }
        putchar('\n');
    }
}
