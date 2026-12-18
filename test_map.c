/* Member 1 test program: explore the dungeon on your own.
   Compile: gcc -Wall -Wextra test_map.c map.c movement.c -o test_map */
#include <stdio.h>
#include "map.h"
#include "movement.h"

#define MAX_STAMINA 20

int main(void)
{
    char map[DUNGEON_H][DUNGEON_W + 1];
    int level = 1;
    int x = 0, y = 0;
    int stamina = MAX_STAMINA;
    int treasure = 0;
    char input[16];
    MoveResult result;

    if (!loadLevel(map, level, &x, &y))
        return 1;

    printf("===== MEMBER 1 MAP TEST =====\n");

    while (1) {
        drawMap(map, x, y);
        printf("Level:%d  Stamina:%d/%d  Treasure:%d\n",
               level, stamina, MAX_STAMINA, treasure);
        printf("Move (w/a/s/d), r = rest, q = quit: ");

        if (scanf("%15s", input) != 1)
            break;

        if (input[0] == 'q' || input[0] == 'Q')
            break;

        if (input[0] == 'r' || input[0] == 'R') {
            int gained = restPlayer(&stamina, MAX_STAMINA, 5);
            printf("You rest and recover %d stamina.\n", gained);
            continue;
        }

        result = movePlayer(map, &x, &y, &stamina, input[0]);
        printMoveMessage(result);

        if (result == MOVE_TREASURE)
            treasure++;

        if (result == MOVE_STAIRS) {
            if (level == MAX_LEVELS) {
                printf("You escaped the dungeon. You win!\n");
                break;
            }
            level++;
            if (!loadLevel(map, level, &x, &y))
                return 1;
            printf("Descending to level %d...\n", level);
        }
    }

    printf("===== TEST FINISHED =====\n");
    return 0;
}
