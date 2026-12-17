#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <time.h>
#include <assert.h>
#include "game.h"
#include "enemy.h"

static void makeSampleMap(char map[ROWS][COLS], int level) {
    for (int r = 0; r < ROWS; r++) {
        for (int c = 0; c < COLS; c++) {
            map[r][c] = (r == 0 || r == ROWS - 1 || c == 0 || c == COLS - 1) ? '#' : '.';
        }
    }
    map[3][5] = '>'; // Stairs
    map[1][1] = (char)('0' + level); // Level marker
}

static Item makeWeapon(const char *name, int dmg) {
    Item it;
    memset(&it, 0, sizeof(Item));
    strncpy(it.name, name, NAME_LEN - 1);
    it.type = ITEM_WEAPON;
    it.data.weaponDamage = dmg;
    return it;
}

static Item makePotion(const char *name, int heal) {
    Item it;
    memset(&it, 0, sizeof(Item));
    strncpy(it.name, name, NAME_LEN - 1);
    it.type = ITEM_POTION;
    it.data.potionHeal = heal;
    return it;
}

static Item makeKey(const char *name, int keyId) {
    Item it;
    memset(&it, 0, sizeof(Item));
    strncpy(it.name, name, NAME_LEN - 1);
    it.type = ITEM_KEY;
    it.data.keyID = keyId;
    return it;
}

int main(void) {
    srand((unsigned int)time(NULL));

    Player p;
    initPlayerProgression(&p, "Hero");
    p.x = 4;
    p.y = 7;

    printf("--- Test 1: Inventory Add, Equip, Use, Drop & Capacity ---\n");
    addItem(&p, makeWeapon("Rusty Dagger", 5));
    addItem(&p, makeWeapon("Iron Sword", 14));
    addItem(&p, makePotion("Health Potion", 30));
    addItem(&p, makeKey("Dungeon Key", 1));
    displayInventory(&p);

    assert(equipWeapon(&p, 1) == 1);
    assert(getEquippedWeaponDamage(&p) == 14);
    assert(equipWeapon(&p, 2) == 0);

    p.hp = 60;
    assert(useItem(&p, 2) == 1);
    assert(p.hp == 90);

    Item dropped;
    assert(dropItem(&p, 2, &dropped) == 1);
    assert(dropped.type == ITEM_KEY && dropped.data.keyID == 1);

    while (p.invCount < MAX_INVENTORY) {
        assert(addItem(&p, makePotion("Mini Vial", 10)) == 1);
    }
    assert(addItem(&p, makePotion("Overflow Vial", 10)) == 0);
    displayInventory(&p);

    printf("\n--- Test 2: Enemy Combat + XP Gain & Level-Up ---\n");
    Enemy enemies[MAX_ENEMIES];
    int enemyCount = 0;
    createEnemies(enemies, &enemyCount);
    assert(enemyCount == 4);

    int totalDmg = p.baseAttack + getEquippedWeaponDamage(&p);
    while (enemies[0].alive == 1) {
        playerAttack(enemies, enemyCount, 0, totalDmg);
    }
    gainXP(&p, xpForEnemy(enemies[0].name));

    int oldMaxHp = p.maxHp;
    gainXP(&p, 120);
    assert(p.level >= 2);
    assert(p.maxHp > oldMaxHp);
    assert(p.hp == p.maxHp);

    enemyAttack(enemies, enemyCount, 3, &p.hp, p.defense);
    assert(p.hp >= 0 && p.hp <= p.maxHp);

    printf("\n--- Test 3: Save & Load Round-Trip ---\n");
    char savedMap[ROWS][COLS];
    int savedLevel = 2;
    makeSampleMap(savedMap, savedLevel);

    assert(saveGame("test_save.dat", &p, savedMap, enemies, enemyCount, savedLevel) == 1);

    Player loadedP;
    char loadedMap[ROWS][COLS];
    Enemy loadedEnemies[MAX_ENEMIES];
    int loadedEnemyCount = 0;
    int loadedLevel = 0;

    memset(&loadedP, 0, sizeof(Player));
    memset(loadedMap, 0, sizeof(loadedMap));
    memset(loadedEnemies, 0, sizeof(loadedEnemies));

    assert(loadGame("test_save.dat", &loadedP, loadedMap, loadedEnemies, &loadedEnemyCount, &loadedLevel) == 1);
    assert(loadedLevel == savedLevel);
    assert(loadedEnemyCount == enemyCount);
    assert(strcmp(loadedP.name, "Hero") == 0);
    assert(loadedP.level == p.level);
    assert(loadedP.invCount == p.invCount);
    assert(getEquippedWeaponDamage(&loadedP) == 14);
    assert(loadedMap[1][1] == '2');
    assert(loadedEnemies[0].alive == 0);
    assert(strcmp(loadedEnemies[3].name, "Dungeon Boss") == 0);

    appendHighScore("test_scores.txt", &loadedP, loadedLevel, "Test Run");

    printf("\n--- Test 4: Invalid Inputs & Missing File ---\n");
    assert(useItem(&loadedP, -1) == 0);
    assert(useItem(&loadedP, 999) == 0);
    assert(dropItem(&loadedP, 999, NULL) == 0);
    assert(loadGame("nonexistent_file_xyz.dat", &loadedP, loadedMap, loadedEnemies, &loadedEnemyCount, &loadedLevel) == 0);

    printf("\nALL TESTS PASSED!\n");
    return 0;
}