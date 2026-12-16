#include<stdio.h>
#include<string.h
#include "enemy.h>
void createEnemies(struct Enemy enemies[]) 
{
    strcpy(enemies[0].name,"Goblin");
    enemies[0].health = 30;
    enemies[0].damage = 5;
    enemies[0].defence = 2;
    enemies[0].x = 5;
    enemies[0].y = 5;
    enemies[0].alive = 1;

strcpy(enemies[0].name,"skeleton");
    enemies[1].health = 50;
    enemies[1].damage = 8;
    enemies[1].defence = 3;
    enemies[1].x = 10;
    enemies[1].y = 10;
    enemies[1].alive = 1;

    strcpy(enemies[2].name, "Orc");
    enemies[2].health = 100;
    enemies[2].damage = 12;
    enemies[2].defence = 5;
    enemies[2].x = 15;
    enemies[2].y = 15;
    enemies[2].alive = 1;










    void showEnemies(struct Enemy enemies[])
{
    int i;

    for(i = 0; i < 3; i++)
    {
        if(enemies[i].alive == 1)
        {
            printf("\nEnemy: %s", enemies[i].name);
            printf("\nHealth: %d", enemies[i].health);
            printf("\nDamage: %d\n", enemies[i].damage);
        }
    }
}

}



void moveEnemies(struct Enemy enemies[], int playerX, int playerY)
{
    int i;

    for(i = 0; i < 3; i++)
    {
        if(enemies[i].alive == 1)
        {
            if(enemies[i].x < playerX)
                enemies[i].x++;

            else if(enemies[i].x > playerX)
                enemies[i].x--;

            if(enemies[i].y < playerY)
                enemies[i].y++;

            else if(enemies[i].y > playerY)
                enemies[i].y--;
        }
    }
}


82  void playerAttack(struct Enemy enemies[], int enemyIndex, int playerDamage)
83  {
84      int damage;
85
86      if(enemies[enemyIndex].alive == 1)
87      {
88          damage = playerDamage - enemies[enemyIndex].defence;
89
90          if(damage < 1)
91          {
92              damage = 1;
93          }
94
95          enemies[enemyIndex].health =
96          enemies[enemyIndex].health - damage;
97
98          printf("\nYou attacked %s!", enemies[enemyIndex].name);
99          printf("\nDamage: %d", damage);
100         printf("\nRemaining Health: %d\n", enemies[enemyIndex].health);
101
102         if(enemies[enemyIndex].health <= 0)
103         {
104             enemies[enemyIndex].alive = 0;
105             printf("\n%s has been defeated!\n", enemies[enemyIndex].name);
106         }
107     }
108     else
109     {
110         printf("\nThis enemy is already defeated!\n");
111     }
112 }

void enemyAttack(struct Enemy enemies[], int enemyIndex,
                 int *playerHealth, int playerDefence)
{
    int damage;

    if(enemies[enemyIndex].alive == 1)
    {
        damage = enemies[enemyIndex].damage - playerDefence;

        if(damage < 1)
        {
            damage = 1;
        }

        *playerHealth = *playerHealth - damage;

        printf("\n%s attacked you!", enemies[enemyIndex].name);
        printf("\nDamage: %d", damage);
        printf("\nYour remaining health: %d\n", *playerHealth);
    }
}