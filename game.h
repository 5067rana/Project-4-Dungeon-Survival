#ifndef GAME_H
#define GAME_H

#define ROWS 20
#define COLS 40
#define MAX_INVENTORY 10
#define MAX_ENEMIES 20
#define NAME_LEN 32

typedef enum {
    ITEM_WEAPON,
    ITEM_POTION,
    ITEM_KEY,
    ITEM_TREASURE
} ItemType;

typedef union {
    int weaponDamage;
    int potionHeal;
    int keyID;
    int goldValue;
} ItemData;

typedef struct {
    char name[NAME_LEN];
    ItemType type;
    ItemData data;
    int isEquipped;
} Item;

typedef struct {
    char name[NAME_LEN];
    int x;
    int y;
    int hp;
    int maxHp;
    int stamina;
    int maxStamina;
    int baseAttack;
    int defense;
    int xp;
    int xpToNextLevel;
    int level;
    int score;
    Item inventory[MAX_INVENTORY];
    int invCount;
    int equippedWeaponIdx; // -1 if none equipped
} Player;

typedef struct {
    char name[NAME_LEN];
    int health;
    int damage;
    int defence;
    int x;
    int y;
    int alive;
} Enemy;

/* Member 3 function prototypes */
void initPlayerProgression(Player *p, const char *name);
void initInventory(Player *p);
int addItem(Player *p, Item newItem);
void displayInventory(const Player *p);
int equipWeapon(Player *p, int index);
int useItem(Player *p, int index);
int dropItem(Player *p, int index, Item *droppedOut);
int getEquippedWeaponDamage(const Player *p);

int xpForEnemy(const char *enemyName);
void gainXP(Player *p, int amount);
void levelUp(Player *p);

int saveGame(const char *filename, const Player *p, const char map[ROWS][COLS],
             const Enemy enemies[], int enemyCount, int currentLevel);
int loadGame(const char *filename, Player *p, char map[ROWS][COLS],
             Enemy enemies[], int *enemyCount, int *currentLevel);
void appendHighScore(const char *filename, const Player *p, int currentLevel, const char *outcome);

#endif