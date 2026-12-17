#include <stdio.h>
#include <string.h>
#include "game.h"

static int isValidIndex(const Player *p, int index) {
    return (p != NULL && index >= 0 && index < p->invCount);
}

static void removeItemAt(Player *p, int index) {
    if (!isValidIndex(p, index)) return;

    if (p->equippedWeaponIdx == index) {
        p->equippedWeaponIdx = -1;
    } else if (p->equippedWeaponIdx > index) {
        p->equippedWeaponIdx--;
    }

    for (int i = index; i < p->invCount - 1; i++) {
        p->inventory[i] = p->inventory[i + 1];
        if (p->inventory[i].type == ITEM_WEAPON && p->inventory[i].isEquipped) {
            p->equippedWeaponIdx = i;
        }
    }

    p->invCount--;
    memset(&p->inventory[p->invCount], 0, sizeof(Item));
}

void initPlayerProgression(Player *p, const char *name) {
    memset(p, 0, sizeof(Player));
    strncpy(p->name, name, NAME_LEN - 1);
    p->name[NAME_LEN - 1] = '\0';

    p->level = 1;
    p->xp = 0;
    p->xpToNextLevel = 50;
    p->maxHp = 100;
    p->hp = 100;
    p->maxStamina = 50;
    p->stamina = 50;
    p->baseAttack = 10;
    p->defense = 4;
    p->score = 0;
    p->equippedWeaponIdx = -1;

    initInventory(p);
}

void initInventory(Player *p) {
    p->invCount = 0;
    p->equippedWeaponIdx = -1;
    memset(p->inventory, 0, sizeof(p->inventory));
}

int addItem(Player *p, Item newItem) {
    if (p->invCount >= MAX_INVENTORY) {
        printf("Inventory full! Drop an item first.\n");
        return 0;
    }

    newItem.isEquipped = 0;
    p->inventory[p->invCount] = newItem;
    p->invCount++;
    printf("Picked up: %s\n", newItem.name);
    return 1;
}

void displayInventory(const Player *p) {
    printf("\n=== Inventory (%d/%d) ===\n", p->invCount, MAX_INVENTORY);
    if (p->invCount == 0) {
        printf("  (empty)\n");
        return;
    }

    for (int i = 0; i < p->invCount; i++) {
        const Item *it = &p->inventory[i];
        printf("[%d] %s ", i, it->name);
        switch (it->type) {
            case ITEM_WEAPON:
                printf("(Weapon, DMG +%d)%s\n",
                       it->data.weaponDamage,
                       it->isEquipped ? " [EQUIPPED]" : "");
                break;
            case ITEM_POTION:
                printf("(Potion, Heal +%d HP)\n", it->data.potionHeal);
                break;
            case ITEM_KEY:
                printf("(Key, ID #%d)\n", it->data.keyID);
                break;
            case ITEM_TREASURE:
                printf("(Treasure, Value %d)\n", it->data.goldValue);
                break;
        }
    }
}

int equipWeapon(Player *p, int index) {
    if (!isValidIndex(p, index)) {
        printf("Invalid item slot.\n");
        return 0;
    }
    if (p->inventory[index].type != ITEM_WEAPON) {
        printf("%s is not a weapon.\n", p->inventory[index].name);
        return 0;
    }

    if (isValidIndex(p, p->equippedWeaponIdx)) {
        p->inventory[p->equippedWeaponIdx].isEquipped = 0;
    }

    p->inventory[index].isEquipped = 1;
    p->equippedWeaponIdx = index;
    printf("Equipped %s (DMG +%d).\n",
           p->inventory[index].name,
           p->inventory[index].data.weaponDamage);
    return 1;
}

int useItem(Player *p, int index) {
    if (!isValidIndex(p, index)) {
        printf("Invalid item slot.\n");
        return 0;
    }

    Item *it = &p->inventory[index];
    if (it->type == ITEM_POTION) {
        int before = p->hp;
        p->hp += it->data.potionHeal;
        if (p->hp > p->maxHp) {
            p->hp = p->maxHp;
        }
        printf("Used %s: recovered %d HP (%d/%d HP).\n",
               it->name, p->hp - before, p->hp, p->maxHp);
        removeItemAt(p, index);
        return 1;
    } else if (it->type == ITEM_WEAPON) {
        return equipWeapon(p, index);
    } else if (it->type == ITEM_TREASURE) {
        p->score += it->data.goldValue;
        printf("Claimed %s for +%d score (Total score: %d).\n",
               it->name, it->data.goldValue, p->score);
        removeItemAt(p, index);
        return 1;
    } else if (it->type == ITEM_KEY) {
        printf("Key #%d is kept in your pack and used automatically on matching locked doors.\n",
               it->data.keyID);
        return 1;
    }

    return 0;
}

int dropItem(Player *p, int index, Item *droppedOut) {
    if (!isValidIndex(p, index)) {
        printf("Invalid item slot.\n");
        return 0;
    }

    if (droppedOut != NULL) {
        *droppedOut = p->inventory[index];
        droppedOut->isEquipped = 0;
    }
    printf("Dropped %s.\n", p->inventory[index].name);
    removeItemAt(p, index);
    return 1;
}

int getEquippedWeaponDamage(const Player *p) {
    if (isValidIndex(p, p->equippedWeaponIdx) &&
        p->inventory[p->equippedWeaponIdx].type == ITEM_WEAPON) {
        return p->inventory[p->equippedWeaponIdx].data.weaponDamage;
    }
    return 0;
}

int xpForEnemy(const char *enemyName) {
    if (enemyName == NULL) return 10;
    if (strcmp(enemyName, "Goblin") == 0) return 15;
    if (strcmp(enemyName, "Skeleton") == 0) return 25;
    if (strcmp(enemyName, "Orc") == 0) return 40;
    if (strcmp(enemyName, "Dungeon Boss") == 0) return 100;
    return 20;
}

void levelUp(Player *p) {
    p->level++;
    p->xp -= p->xpToNextLevel;
    p->xpToNextLevel = (int)(p->xpToNextLevel * 1.5);
    if (p->xpToNextLevel < 25) {
        p->xpToNextLevel = 25;
    }

    p->maxHp += 20;
    p->maxStamina += 10;
    p->baseAttack += 4;
    p->defense += 2;
    p->hp = p->maxHp;
    p->stamina = p->maxStamina;

    printf("\n*** LEVEL UP! You reached Level %d! ***\n", p->level);
    printf("Max HP: %d | Max Stamina: %d | ATK: %d | DEF: %d\n",
           p->maxHp, p->maxStamina, p->baseAttack, p->defense);
}

void gainXP(Player *p, int amount) {
    if (amount <= 0) return;
    p->xp += amount;
    p->score += amount;
    printf("Gained %d XP.\n", amount);

    while (p->xp >= p->xpToNextLevel) {
        levelUp(p);
    }
    printf("Progress: %d/%d XP to next level.\n", p->xp, p->xpToNextLevel);
}

int saveGame(const char *filename, const Player *p, const char map[ROWS][COLS],
             const Enemy enemies[], int enemyCount, int currentLevel) {
    FILE *fp = fopen(filename, "wb");
    if (fp == NULL) {
        perror("Error opening save file");
        return 0;
    }

    int ok = 1;
    if (fwrite(&currentLevel, sizeof(int), 1, fp) != 1) ok = 0;
    if (ok && fwrite(p, sizeof(Player), 1, fp) != 1) ok = 0;
    if (ok && fwrite(map, sizeof(char), ROWS * COLS, fp) != (size_t)(ROWS * COLS)) ok = 0;
    if (ok && fwrite(&enemyCount, sizeof(int), 1, fp) != 1) ok = 0;
    if (ok && enemyCount > 0) {
        if (fwrite(enemies, sizeof(Enemy), (size_t)enemyCount, fp) != (size_t)enemyCount) {
            ok = 0;
        }
    }

    fclose(fp);
    if (ok) {
        printf("Game saved to '%s'.\n", filename);
    } else {
        printf("Failed to write complete save data to '%s'.\n", filename);
    }
    return ok;
}

int loadGame(const char *filename, Player *p, char map[ROWS][COLS],
             Enemy enemies[], int *enemyCount, int *currentLevel) {
    FILE *fp = fopen(filename, "rb");
    if (fp == NULL) {
        perror("Error opening save file");
        return 0;
    }

    int loadedLevel = 0;
    int loadedEnemies = 0;
    Player tempPlayer;
    char tempMap[ROWS][COLS];
    Enemy tempEnemies[MAX_ENEMIES];

    int ok = 1;
    if (fread(&loadedLevel, sizeof(int), 1, fp) != 1) ok = 0;
    if (ok && fread(&tempPlayer, sizeof(Player), 1, fp) != 1) ok = 0;
    if (ok && fread(tempMap, sizeof(char), ROWS * COLS, fp) != (size_t)(ROWS * COLS)) ok = 0;
    if (ok && fread(&loadedEnemies, sizeof(int), 1, fp) != 1) ok = 0;
    if (ok && (loadedEnemies < 0 || loadedEnemies > MAX_ENEMIES)) ok = 0;
    if (ok && loadedEnemies > 0) {
        if (fread(tempEnemies, sizeof(Enemy), (size_t)loadedEnemies, fp) != (size_t)loadedEnemies) {
            ok = 0;
        }
    }

    fclose(fp);

    if (!ok) {
        printf("Save file '%s' is missing or corrupted.\n", filename);
        return 0;
    }

    *currentLevel = loadedLevel;
    *p = tempPlayer;
    memcpy(map, tempMap, sizeof(tempMap));
    *enemyCount = loadedEnemies;
    if (loadedEnemies > 0) {
        memcpy(enemies, tempEnemies, sizeof(Enemy) * (size_t)loadedEnemies);
    }

    printf("Loaded game from '%s' (Level %d, Player Lv.%d).\n",
           filename, *currentLevel, p->level);
    return 1;
}

void appendHighScore(const char *filename, const Player *p, int currentLevel, const char *outcome) {
    FILE *fp = fopen(filename, "a");
    if (fp == NULL) {
        perror("Error opening high score file");
        return;
    }
    fprintf(fp, "Player: %s | Level: %d | XP: %d | Score: %d | Status: %s\n",
            p->name, currentLevel, p->xp, p->score, outcome);
    fclose(fp);
}