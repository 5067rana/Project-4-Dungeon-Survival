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

}