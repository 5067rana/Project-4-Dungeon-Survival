#include <stdio.h>
#include <ctype.h>
#include "movement.h"

MoveResult movePlayer(char map[DUNGEON_H][DUNGEON_W + 1],
                      int *x, int *y, int *stamina, char key)
{
    int newX = *x;
    int newY = *y;
    char tile;

    key = (char)tolower((unsigned char)key);

    if (key == 'w')      newY--;
    else if (key == 's') newY++;
    else if (key == 'a') newX--;
    else if (key == 'd') newX++;
    else return MOVE_INVALID_KEY;

    if (newX < 0 || newX >= DUNGEON_W || newY < 0 || newY >= DUNGEON_H)
        return MOVE_OUT_OF_MAP;

    tile = map[newY][newX];
    if (tile == TILE_WALL)
        return MOVE_WALL;

    if (*stamina <= 0)
        return MOVE_TOO_TIRED;

    /* The move is valid: update position and use 1 stamina */
    *x = newX;
    *y = newY;
    (*stamina)--;

    if (tile == TILE_TREASURE) {
        map[newY][newX] = TILE_FLOOR;
        return MOVE_TREASURE;
    }
    if (tile == TILE_ITEM) {
        map[newY][newX] = TILE_FLOOR;
        return MOVE_ITEM;
    }
    if (tile == TILE_STAIRS)
        return MOVE_STAIRS;

    return MOVE_OK;
}

int restPlayer(int *stamina, int maxStamina, int amount)
{
    int before = *stamina;

    *stamina += amount;
    if (*stamina > maxStamina)
        *stamina = maxStamina;
    return *stamina - before;
}

const char *getMoveMessage(MoveResult result)
{
    switch (result) {
        case MOVE_INVALID_KEY: return "Invalid key! Use w/a/s/d, r to rest, q to quit.";
        case MOVE_OUT_OF_MAP:  return "You cannot leave the dungeon!";
        case MOVE_WALL:        return "That is a wall!";
        case MOVE_TOO_TIRED:   return "You are too tired! Press r to rest.";
        case MOVE_TREASURE:    return "You found treasure!";
        case MOVE_ITEM:        return "You picked up an item!";
        case MOVE_STAIRS:      return "You reached the stairs!";
        default:               return "";
    }
}

void printMoveMessage(MoveResult result)
{
    const char *message = getMoveMessage(result);

    if (message[0] != '\0')
        printf("%s\n", message);
}
