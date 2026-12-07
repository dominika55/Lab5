#ifndef ENTITY_H
#define ENTITY_H

#include "player.h"

#define ENTITY_MIN_COUNT       8
#define ENTITY_MAX_COUNT       15
#define TREE_HP_BASE           10
#define ROCK_HP_BASE           15
#define MONSTER_HP_BASE        20
#define MONSTER_ATTACK_BASE    4
#define MONSTER_DEFENSE_BASE   1
#define MONSTER_GOLD_BASE      10
#define HEAL_HP_RESTORE        15
#define HEAL_STAMINA_RESTORE   10
#define ENTITY_LEVEL_MULT      1.5
#define TROPHY_CHANCE_PERCENT  30
#define ENTITY_DENSITY_PERCENT 5
#define PREY_HP_BASE           5
#define PREY_GOLD_BASE         30
#define PREY_FLEE_RADIUS       3
#define PREY_SPAWN_PERCENT     5


typedef enum EntityType {
    ENT_TREE = 0,
    ENT_ROCK,
    ENT_HEAL,
    ENT_MONSTER,
    ENT_PREY,
    ENT_COUNT
} EntityType;


typedef struct Entity {
    EntityType type;
    char       symbol;
    int        x;
    int        y;
    int        hp;
    int        max_hp;
    int        attack;
    int        defense;
    int        drop_item_id;
    int        is_alive;
} Entity;


Entity *entity_create_array(int count, int floor, int map_width, int map_height);
void    entity_destroy_array(Entity *entities);

void    entity_generate(Entity *entities, int count, int floor, int map_width, int map_height);
int     entity_interact(Entity *entities, int count, int tx, int ty, Player *p);
int     entity_count_by_area(int map_width, int map_height);
int     entity_move_preys(Entity *entities, int count, Player *p, int map_width, int map_height);

#endif // ENTITY_H
