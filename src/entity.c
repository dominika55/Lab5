#include "entity.h"
#include <stdio.h>
#include <stdlib.h>


static int damage_calc(int attack, int defense) {
    int dmg = attack - defense / 2;
    if (dmg < 1) dmg = 1;
    return dmg;
}

static int add_item_to_inventory(Player *p, int item_id) {
    for (int i = 0; i < INVENTORY_SIZE; ++i) {
        if (p->inventory[i] == ITEM_EMPTY) {
            p->inventory[i] = (ItemType)item_id;
            return 1;
        }
    }
    return 0;
}

int entity_count_by_area(int map_width, int map_height) {
    int area = map_width * map_height;
    int count = (area * ENTITY_DENSITY_PERCENT) / 100;
    if (count < 1) count = 1;
    return count;
}

Entity *entity_create_array(int count, int floor, int map_width, int map_height) {
    Entity *entities = (Entity *)malloc(count * sizeof(Entity));
    if (entities == NULL) {
        printf("Ошибка: не удалось выделить память под сущности\n");
        return NULL;
    }

    entity_generate(entities, count, floor, map_width, map_height);
    return entities;
}

void entity_destroy_array(Entity *entities) {
    if (entities == NULL) return;
    printf("Память массива сущностей по адресу %p освобождена\n", (void *)entities);
    free(entities);
}

static int entity_cell_occupied(const Entity *entities, int generated_count, int x, int y) {
    for (int k = 0; k < generated_count; ++k) {
        if (entities[k].is_alive && entities[k].x == x && entities[k].y == y)
            return 1;
    }
    return 0;
}

void entity_generate(Entity *entities, int count, int floor, int map_width, int map_height) {
    if (entities == NULL) return;

    double mult = 1.0;
    for (int i = 1; i < floor; ++i) mult *= ENTITY_LEVEL_MULT;

    for (int i = 0; i < count; ++i) {
        int r = rand() % 100;
        if (r < 30)       entities[i].type = ENT_TREE;
        else if (r < 55)  entities[i].type = ENT_ROCK;
        else if (r < 70)  entities[i].type = ENT_HEAL;
        else if (r < 85)  entities[i].type = ENT_MONSTER;
        else              entities[i].type = ENT_PREY;

        switch (entities[i].type) {
            case ENT_TREE:
                entities[i].symbol = 'T';
                entities[i].hp = (int)(TREE_HP_BASE * mult);
                entities[i].attack = 0;
                entities[i].defense = 0;
                entities[i].drop_item_id = ITEM_WOOD;
                break;
            case ENT_ROCK:
                entities[i].symbol = 'R';
                entities[i].hp = (int)(ROCK_HP_BASE * mult);
                entities[i].attack = 0;
                entities[i].defense = 0;
                entities[i].drop_item_id = ITEM_STONE;
                break;
            case ENT_HEAL:
                entities[i].symbol = '+';
                entities[i].hp = 1;
                entities[i].attack = 0;
                entities[i].defense = 0;
                entities[i].drop_item_id = 0;
                break;
            case ENT_MONSTER:
                entities[i].symbol = 'M';
                entities[i].hp = (int)(MONSTER_HP_BASE * mult);
                entities[i].attack = (int)(MONSTER_ATTACK_BASE * mult);
                entities[i].defense = (int)(MONSTER_DEFENSE_BASE * mult);
                entities[i].drop_item_id = 0;
                break;
            case ENT_PREY:
                entities[i].symbol = 'r';
                entities[i].hp = PREY_HP_BASE;
                entities[i].attack = 0;
                entities[i].defense = 0;
                entities[i].drop_item_id = ITEM_WOOL;
                break;
            default:
                break;
        }

        entities[i].max_hp = entities[i].hp;

        int placed = 0;
        for (int tries = 0; tries < ENTITY_SPAWN_TRIES; ++tries) {
            int x = 1 + rand() % (map_width - 2);
            int y = 1 + rand() % (map_height - 2);
            if (!entity_cell_occupied(entities, i, x, y)) {
                entities[i].x = x;
                entities[i].y = y;
                placed = 1;
                break; 
            }
        }
        if (!placed) {
            entities[i].is_alive = 0;
            continue;
        }
        entities[i].is_alive = 1;
        entities[i].stuck = 0;
    }
}

int entity_interact(Entity *entities, int count, int tx, int ty, Player *p) {
    if (entities == NULL || p == NULL) return 0;

    for (int i = 0; i < count; ++i) {
        if (!entities[i].is_alive) continue;
        if (entities[i].x != tx || entities[i].y != ty) continue;

        Entity *e = &entities[i];

        if (e->type == ENT_HEAL) {
            p->hp += HEAL_HP_RESTORE;
            if (p->hp > p->max_hp) p->hp = p->max_hp;
            p->stamina += HEAL_STAMINA_RESTORE;
            if (p->stamina > p->max_stamina) p->stamina = p->max_stamina;
            e->is_alive = 0;
            snprintf(p->last_event, sizeof(p->last_event), "Вы съели ягоды: +%d HP, +%d выносливости", HEAL_HP_RESTORE, HEAL_STAMINA_RESTORE);
            return 2;
        }

        if (e->type == ENT_TREE || e->type == ENT_ROCK) {
            int dmg = damage_calc(p->attack, 0);
            e->hp -= dmg;

            if (e->hp <= 0) {
                e->is_alive = 0;
                p->resources_gathered++;
                if (add_item_to_inventory(p, e->drop_item_id)) {
                    snprintf(p->last_event, sizeof(p->last_event), "Ресурс уничтожен. Получено: %s", item_name(e->drop_item_id));
                } else {
                    snprintf(p->last_event, sizeof(p->last_event), "Рюкзак полон! Ресурс пропал.");
                }
            } else {
                snprintf(p->last_event, sizeof(p->last_event), "Вы добыли %s: -%d прочности", item_name(e->drop_item_id), dmg);
            }
            return 1;
        }

        if (e->type == ENT_MONSTER) {
            int hero_dmg = damage_calc(p->attack, e->defense);
            int mon_dmg = damage_calc(e->attack, p->defense);

            e->hp -= hero_dmg;

            if (e->hp <= 0) {
                e->is_alive = 0;
                p->monsters_killed++;
                p->gold += MONSTER_GOLD_BASE;

                if (rand() % 100 < TROPHY_CHANCE_PERCENT) {
                    int trophies[] = { ITEM_BONE, ITEM_WOOL, ITEM_FEATHER };
                    int trophy = trophies[rand() % 3];

                    if (add_item_to_inventory(p, trophy)) {
                        snprintf(p->last_event, sizeof(p->last_event), "Монстр побеждён! +%d золота, трофей: %s", MONSTER_GOLD_BASE, item_name(trophy));
                    } else {
                        snprintf(p->last_event, sizeof(p->last_event), "Монстр побеждён! +%d золота, рюкзак полон", MONSTER_GOLD_BASE);
                    }
                } else {
                    snprintf(p->last_event, sizeof(p->last_event), "Монстр побеждён! +%d золота", MONSTER_GOLD_BASE);
                }
                return 1;
            }
            
            p->hp -= mon_dmg;
            snprintf(p->last_event, sizeof(p->last_event), "Бой: -%d урона монстру, монстр ответил -%d HP", hero_dmg, mon_dmg);
            if (p->hp <= 0) { p->hp = 0; return -1; }
            return 1;
        }

        if (e->type == ENT_PREY) {
            if (!e->stuck) {
                snprintf(p->last_event, sizeof(p->last_event), "Зверёк увернулся и убежал!");
                return 1;
            }
            e->is_alive = 0;
            p->gold += PREY_GOLD_BASE;

            if (add_item_to_inventory(p, e->drop_item_id)) {
                snprintf(p->last_event, sizeof(p->last_event), "Вы поймали дичь! +%d золота, ресурс: %s", PREY_GOLD_BASE, item_name(e->drop_item_id));
            } else {
                snprintf(p->last_event, sizeof(p->last_event), "Вы поймали дичь! +%d золота, но рюкзак полон — ресурс пропал.", PREY_GOLD_BASE);
            }
            return 1;
        }
    }

    return 0;
}

static int prey_cell_blocked(Entity *entities, int count, int self, int x, int y, Player *p) {
    if (x == p->x && y == p->y) return 1;
    for (int k = 0; k < count; ++k) {
        if (k == self) continue;
        if (entities[k].is_alive && entities[k].x == x && entities[k].y == y)
            return 1;
    }
    return 0;
}

int entity_move_preys(Entity *entities, int count, Player *p, int map_width, int map_height) {
    if (entities == NULL || p == NULL) return 0;

    for (int i = 0; i < count; ++i) {
        if (!entities[i].is_alive) continue;
        if (entities[i].type != ENT_PREY) continue;

        int dx = entities[i].x - p->x;
        int dy = entities[i].y - p->y;
        int dist_x = dx < 0 ? -dx : dx;
        int dist_y = dy < 0 ? -dy : dy;

        if (dist_x > PREY_FLEE_RADIUS || dist_y > PREY_FLEE_RADIUS) {
            entities[i].stuck = 0;
            continue;
        }

        if (dx == 0 && dy == 0) {
            entities[i].stuck = 0;
            continue;
        }

        int sx = (dx > 0) - (dx < 0);
        int sy = (dy > 0) - (dy < 0);

        int moved = 0;

        if (dist_x >= dist_y) {
            if (sx != 0) {
                int nx = entities[i].x + sx;
                int ny = entities[i].y;
                if (nx >= 1 && nx <= map_width - 2 &&
                    ny >= 1 && ny <= map_height - 2 &&
                    !prey_cell_blocked(entities, count, i, nx, ny, p)) {
                    entities[i].x = nx;
                    moved = 1;
                }
            }
            if (!moved && sy != 0) {
                int nx = entities[i].x;
                int ny = entities[i].y + sy;
                if (nx >= 1 && nx <= map_width - 2 &&
                    ny >= 1 && ny <= map_height - 2 &&
                    !prey_cell_blocked(entities, count, i, nx, ny, p)) {
                    entities[i].y = ny;
                    moved = 1;
                }
            }
        } else {
            if (sy != 0) {
                int nx = entities[i].x;
                int ny = entities[i].y + sy;
                if (nx >= 1 && nx <= map_width - 2 &&
                    ny >= 1 && ny <= map_height - 2 &&
                    !prey_cell_blocked(entities, count, i, nx, ny, p)) {
                    entities[i].y = ny;
                    moved = 1;
                }
            }
            if (!moved && sx != 0) {
                int nx = entities[i].x + sx;
                int ny = entities[i].y;
                if (nx >= 1 && nx <= map_width - 2 &&
                    ny >= 1 && ny <= map_height - 2 &&
                    !prey_cell_blocked(entities, count, i, nx, ny, p)) {
                    entities[i].x = nx;
                    moved = 1;
                }
            }
        }

        entities[i].stuck = moved ? 0 : 1;
    }
    return 0;
}
