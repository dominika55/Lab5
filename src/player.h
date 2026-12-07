#ifndef PLAYER_H
#define PLAYER_H

#define STR_NAME_LEN     33
#define INVENTORY_SIZE   10

#define PLAYER_MAX_HP        100
#define PLAYER_MAX_STAMINA   50
#define PLAYER_START_GOLD    0
#define PLAYER_START_ATTACK   5
#define PLAYER_START_DEFENSE  2

#define BUFF_CHANCE_PERCENT   5
#define BUFF_DURATION_TURNS   10
#define POISON_HP_PER_STEP    2
#define STRAIN_STAMINA_X2     2


typedef enum ItemType {
    ITEM_EMPTY = 0,
    ITEM_WOOD,
    ITEM_STONE,
    ITEM_SEEDS,
    ITEM_BERRIES,
    ITEM_WATER,
    ITEM_SAND,
    ITEM_STICK,
    ITEM_COAL,
    ITEM_BARK,
    ITEM_BONE,
    ITEM_WOOL,
    ITEM_FEATHER,
    ITEM_COUNT         
} ItemType;


typedef enum StatusEffect {
    STATUS_HEALTHY = 0,
    STATUS_STRAIN,
    STATUS_POISON,
    STATUS_VIGOR,
    STATUS_COUNT
} StatusEffect;


typedef struct Buff {
    StatusEffect type;
    int          turns_left;
} Buff;

typedef struct GameTime {
    int day;
    int hour;
} GameTime;


typedef struct Player {
    char     name[STR_NAME_LEN];
    int      hp;
    int      max_hp;
    int      stamina;
    int      max_stamina;
    int      gold;
    int      attack;
    int      defense;
    int      resources_gathered;
    int      monsters_killed;
    int      x;
    int      y;
    ItemType inventory[INVENTORY_SIZE];
    Buff     buff;
} Player;


Player *player_create(const char *name);
void    player_destroy(Player *p);

GameTime *time_create(void);
void      time_destroy(GameTime *t);
void      time_print(const GameTime *t);
int       time_wait(GameTime *t, int hours);
void      time_sleep(GameTime *t, Player *p);

void player_print_card(const Player *p);
const char *item_name(ItemType t);

void player_print_inventory(const Player *p);
void player_put_item(Player *p);
void player_drop_item(Player *p);
void player_remove_duplicates(Player *p);
void player_search_item(const Player *p);

void buff_init(Buff *b);
void buff_apply(Buff *b, StatusEffect type);
void buff_tick(Buff *b);
const char *buff_name(StatusEffect type);

#endif // PLAYER_H
