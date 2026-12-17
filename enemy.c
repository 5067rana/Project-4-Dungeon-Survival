#include<stdio.h>
#include<string.h>
#include <"enemy.h>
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
strcpy(enemies[3].name, "Dungeon Boss");
    enemies[3].health = 200;
    enemies[3].damage = 25;
    enemies[3].defence = 10;
    enemies[3].x = 20;
    enemies[3].y = 20;
    enemies[3].alive = 1;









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
    int distance;

    for(i = 0; i < 3; i++)
    {
        if(enemies[i].alive == 1)
        {
            distance = abs(enemies[i].x - playerX)
                     + abs(enemies[i].y - playerY);

            if(distance <= 5)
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
}

void playerAttack(struct Enemy enemies[], int enemyIndex, int playerDamage)
{
    int damage;
    int critical;

    if(enemies[enemyIndex].alive == 1)
    {
        critical = rand() % 5;

        damage = playerDamage - enemies[enemyIndex].defence;

        if(damage < 1)
            damage = 1;

        if(critical == 0)
        {
            damage = damage * 2;
            printf("\nCritical Hit!");
        }

        enemies[enemyIndex].health -= damage;

        printf("\nYou attacked %s!", enemies[enemyIndex].name);
        printf("\nDamage: %d", damage);
        printf("\nRemaining Health: %d\n", enemies[enemyIndex].health);

        if(enemies[enemyIndex].health <= 0)
        {
            enemies[enemyIndex].alive = 0;
            printf("\n%s has been defeated!\n", enemies[enemyIndex].name);
        }
    }
    else
    {
        printf("\nThis enemy is already defeated!\n");
    }
}

void enemyAttack(struct Enemy enemies[], int enemyIndex,
                 int *playerHealth, int playerDefence)
{
    int damage;

    if(enemyIndex < 0 || enemyIndex >= 4)
        return;

    if(playerHealth == NULL)
        return;

    if(enemies[enemyIndex].alive == 1)
    {
        damage = enemies[enemyIndex].damage - playerDefence;

        if(damage < 1)
            damage = 1;

        if(enemyIndex == 3 && enemies[3].health <= 100)
        {
            damage = damage + 10;
            printf("\nDungeon Boss uses POWER ATTACK!");
        }

        *playerHealth -= damage;

        if(*playerHealth < 0)
            *playerHealth = 0;

        printf("\n%s attacked you!", enemies[enemyIndex].name);
        printf("\nDamage: %d", damage);
        printf("\nYour remaining health: %d\n", *playerHealth);
    }
}