
struct enemy{
    char name [30];

};

struct enemy {

char name [30];
int health;
int damage;

int defence;

int x,y;
int alive;
}
void shwonEnemies(strucy Enemy enemies[]);
void moveEnemies(struct Enemy enemies[], int playerX, int playerY);
#endif