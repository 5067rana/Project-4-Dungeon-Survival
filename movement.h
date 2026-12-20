#ifndef MOVEMENT_H
#define MOVEMENT_H

#include "map.h"

/* Member 1: player movement with validation */

typedef enum {
    MOVE_OK,           /* moved onto a normal floor tile       */
    MOVE_INVALID_KEY,  /* key was not w/a/s/d                  */
    MOVE_OUT_OF_MAP,   /* tried to leave the map               */
    MOVE_WALL,         /* tried to walk into a wall            */
    MOVE_TOO_TIRED,    /* stamina is 0, player must rest       */
    MOVE_TREASURE,     /* moved onto treasure (now collected)  */
    MOVE_ITEM,         /* moved onto an item (now picked up)   */
    MOVE_STAIRS        /* moved onto the stairs                */
} MoveResult;

/* Tries to move the player one step using key w/a/s/d (upper or lower
   case). Changes *x, *y and *stamina only when the move succeeds.
   Treasure and item tiles become floor after the player steps on them. */
MoveResult movePlayer(char map[DUNGEON_H][DUNGEON_W + 1],
                      int *x, int *y, int *stamina, char key);

/* Restores stamina (up to maxStamina). Returns the amount restored. */
int restPlayer(int *stamina, int maxStamina, int amount);

/* Prints a message that explains a MoveResult. */
void printMoveMessage(MoveResult result);

/* Returns the message text for a MoveResult (empty string if none). */
const char *getMoveMessage(MoveResult result);

#endif
