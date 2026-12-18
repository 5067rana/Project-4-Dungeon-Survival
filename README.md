SP_Lab_Project_No_4_Dungeon_Survival(C Programming Project)
# Dungeon Survival

C programming lab project integrating map loading, movement, enemy combat, inventory, progression, and save/load support[cite: 1, 3, 7, 9, 10, 13].

## How to Run (Windows / PowerShell)
Open the project folder in VS Code's terminal and run:

```powershell
gcc -Wall -Wextra -std=c11 -mconsole main.c map.c movement.c enemy.c member3.c -o game.exe; if ($?) { .\game.exe }
