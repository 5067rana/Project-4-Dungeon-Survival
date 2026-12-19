SP_Lab_Project_No_4_Dungeon_Survival(C Programming Project)
# Dungeon Survival

A multi-level console ASCII roguelike game written in C, featuring map rendering, movement, enemy encounters, combat, inventory management, XP/level-up progression, high-score logging, and save/load persistence.

## Project Structure

- `main.c` — Game loop, screen clearing, HUD, enemy map overlay, input handling, and module integration
- `game.h` — Shared structs, constants, and progression/inventory/persistence declarations
- `member3.c` — Inventory management, XP/level-up system, high scores, and binary save/load persistence
- `map.c` / `map.h` — Level loading and ASCII dungeon rendering
- `movement.c` / `movement.h` — Player movement, collision checks, and tile interaction messages
- `enemy.c` / `enemy.h` — Enemy spawning, AI movement, and combat math
- `level1.txt`, `level2.txt`, `level3.txt` — Dungeon floor layouts

## Build & Run (Windows PowerShell with MinGW `gcc`)

Compile and launch:

```powershell
gcc -Wall -Wextra -std=c11 -mconsole main.c map.c movement.c enemy.c member3.c -o game.exe; if ($?) { .\game.exe }
