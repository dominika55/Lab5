#include "map.h"
#include <stdio.h>
#include <stdlib.h>


Map *map_create(int width, int height) {
    Map *m = (Map *)malloc(sizeof(Map));
    if (m == NULL) {
        printf("Ошибка: не удалось выделить память под карту\n");
        return NULL;
    }

    m->grid = (TileType **)malloc(height * sizeof(TileType *));
    if (m->grid == NULL) {
        printf("Ошибка: не удалось выделить память под строки карты\n");
        free(m);
        return NULL;
    }

    for (int i = 0; i < height; ++i) {
        m->grid[i] = (TileType *)calloc(width, sizeof(TileType));
        if (m->grid[i] == NULL) {
            printf("Ошибка: не удалось выделить память под столбцы карты\n");
            for (int j = 0; j < i; ++j) free(m->grid[j]);
            free(m->grid);
            free(m);
            return NULL;
        }
    }

    m->width  = width;
    m->height = height;
    m->floor  = 1;

    m->entities = NULL;
    m->entity_count = 0;

    return m;
}

void map_destroy(Map *m) {
    if (m == NULL) return;

    map_clear_entities(m);

    for (int i = 0; i < m->height; ++i) free(m->grid[i]);
    free(m->grid);
    printf("Память структуры по адресу %p освобождена\n", (void *)m);
    free(m);
}

void map_spawn_entities(Map *m, Player *p) {
    if (m == NULL || p == NULL) return;

    map_clear_entities(m);

    int count = entity_count_by_area(m->width, m->height);
    m->entities = entity_create_array(count, m->floor, m->width, m->height, p);
    m->entity_count = (m->entities != NULL) ? count : 0;
    if (m->entities == NULL) return;

    int cx = m->width / 2;
    int cy = m->height / 2;
    int ex = m->width - 2;
    int ey = m->height - 2;

    for (int i = 0; i < m->entity_count; ++i) {
        if (!m->entities[i].is_alive) continue;
        if ((m->entities[i].x == cx && m->entities[i].y == cy) ||
            (m->entities[i].x == ex && m->entities[i].y == ey)) {
            m->entities[i].is_alive = 0;
        }
    }
}

void map_clear_entities(Map *m) {
    if (m == NULL) return;
    if (m->entities != NULL) {
        entity_destroy_array(m->entities);
        m->entities = NULL;
    }
    m->entity_count = 0;
}

void map_generate(Map *m, Player *p) {
    if (m == NULL) return;

    for (int i = 0; i < m->height; ++i) {
        for (int j = 0; j < m->width; ++j) {
            if (i == 0 || i == m->height - 1 || j == 0 || j == m->width - 1) {
                m->grid[i][j] = TILE_WALL;
            }else {
                m->grid[i][j] = TILE_EMPTY;
                }
            }
        }

    int cx = m->width / 2;
    int cy = m->height / 2;
    m->grid[cy][cx] = TILE_EMPTY;

    m->grid[m->height - 2][m->width - 2] = TILE_EXIT;

    map_spawn_entities(m, p);
}

void map_print(const Map *m, const Player *p, const GameTime *t) {
    if (m == NULL || p == NULL || t == NULL) return;

    int used = 0;
    for (int k = 0; k < INVENTORY_SIZE; ++k) {
    if (p->inventory[k] != ITEM_EMPTY) used++;
    }

    printf("\nHP: %d/%d | Выносливость: %d/%d | Золото: %d | Этаж: %d | Время: %02d:00 | Рюкзак: %d/%d",
           p->hp, p->max_hp, p->stamina, p->max_stamina,
           p->gold, m->floor, t->hour, used, INVENTORY_SIZE);

    if (p->buff.type != STATUS_HEALTHY) {
        printf(" | %s (%d)", buff_name(p->buff.type), p->buff.turns_left);
    }
    printf("\n");

    for (int i = 0; i < m->height; ++i) {
        for (int j = 0; j < m->width; ++j) {
            if (i == p->y && j == p->x) {
                putchar('@');
                continue;
            }

            char cell = 0;
            for (int k = 0; k < m->entity_count; ++k) {
                if (m->entities[k].is_alive &&
                    m->entities[k].x == j &&
                    m->entities[k].y == i) {
                    cell = m->entities[k].symbol;
                    break;
                }
            }
            if (cell != 0) {
                putchar(cell);
                continue;
            }

            switch (m->grid[i][j]) {
                case TILE_WALL:  putchar('#'); break;
                case TILE_EMPTY: putchar('.'); break;
                case TILE_EXIT:  putchar('Q'); break;
                default:         putchar(' '); break;
            }
        }
        putchar('\n');
    }

    printf("\nПоследнее событие: %s\n", p->last_event);
}

int map_step(Map *m, Player *p, GameTime *t, Direction dir) {
    if (m == NULL || p == NULL || t == NULL) return 0;
    if (dir == DIR_QUIT) return 0;

    int nx = p->x, ny = p->y;
    switch (dir) {
        case DIR_UP:    ny--; break;
        case DIR_DOWN:  ny++; break;
        case DIR_LEFT:  nx--; break;
        case DIR_RIGHT: nx++; break;
        default:        return 1;
    }

    if (nx < 0 || nx >= m->width || ny < 0 || ny >= m->height) return 1;

    int interaction = entity_interact(m->entities, m->entity_count, nx, ny, p);
    if (interaction != 0) {
        if (interaction == -1) return -1;
        p->stamina -= 2;
        if (p->stamina <= 0) { p->stamina = 0; return -1; }
        if (interaction == 2) { p->x = nx; p->y = ny; } 
        entity_move_preys(m->entities, m->entity_count, p, m->width, m->height);  
        return 1;
}

    if (m->grid[ny][nx] == TILE_WALL) {
        snprintf(p->last_event, sizeof(p->last_event), "Там препятствие!");
        return 1;
    }

    p->x = nx;
    p->y = ny;

    int stamina_cost = STEP_COST;
    if (p->buff.type == STATUS_STRAIN) stamina_cost *= STRAIN_STAMINA_X2;
    if (p->buff.type == STATUS_VIGOR)  stamina_cost = 0;

    if (stamina_cost > 0 && p->stamina > 0) p->stamina -= stamina_cost;
    if (p->stamina <= 0) { p->stamina = 0; return -1; }

    if (p->buff.type == STATUS_POISON) {
        p->hp -= POISON_HP_PER_STEP;
        if (p->hp <= 0) { p->hp = 0; return -1; }
    }

    if (t->hour == 2) return -1;

    buff_tick(&p->buff);

    if (rand() % 100 < BUFF_CHANCE_PERCENT) {
        int r = rand() % 3;
        if (r == 0) {
            buff_apply(&p->buff, STATUS_STRAIN);
            printf("Колючка. Эффект: %s (%d шагов).\n", buff_name(STATUS_STRAIN), BUFF_DURATION_TURNS);
        } else if (r == 1) {
            buff_apply(&p->buff, STATUS_POISON);
            printf("Странная ягода. Эффект: %s (%d шагов).\n", buff_name(STATUS_POISON), BUFF_DURATION_TURNS);
        } else {
            buff_apply(&p->buff, STATUS_VIGOR);
            printf("Странная ягода. Эффект: %s (%d шагов).\n", buff_name(STATUS_VIGOR), BUFF_DURATION_TURNS);
        }
    }

    if (m->grid[ny][nx] == TILE_EXIT) {
        if (p->stamina < STAIR_COST) {
            snprintf(p->last_event, sizeof(p->last_event), "Не хватает сил на переход!");
            return 1;
        }

        m->floor += 1;
        int reward = GOLD_PER_FLOOR * m->floor;
        p->gold += reward;

        p->stamina -= STAIR_COST;

        t->hour += 1;
        if (t->hour >= 24) { t->hour -= 24; t->day++; }

        printf("\n>>> Переход на этаж %d! Награда: +%d золота\n", m->floor, reward);

        map_generate(m, p);
        p->x = m->width / 2;
        p->y = m->height / 2;

        if (t->hour == 2) return -1;
    }
    entity_move_preys(m->entities, m->entity_count, p, m->width, m->height);
    return 1;
}
