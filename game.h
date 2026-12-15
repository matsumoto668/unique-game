#ifndef NEW_MOON_GAME_H
#define NEW_MOON_GAME_H

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <wchar.h>

enum { MAP_W = 26, MAP_H = 16, NAME_CAP = 24, MAX_MONSTERS = 3 };
enum { NIGHT = 1200, LAST_HOUR = 1500, FIRST_DAY = 2, LAST_DAY = 8 };

typedef enum {
    GRASS, BORDER, TILLED, FIELD, TREE, ROCK, WEEDS, CREEK, RIVER, SEA,
    PATH, BRIDGE, BROKEN, HOUSE, DOOR, BOX, NOTICE, SEED_STALL, ANIMAL_STALL,
    FURNITURE_STALL, CLINIC, REST_HOUSE, STORE, FISHER, CARPENTER
} Tile;

typedef enum { HOE, PLANT, WATER, AXE, PICK, SICKLE, ROD, SWORD, TOOL_COUNT } Tool;
typedef enum { WHEAT, CABBAGE, CARROT, STRAWBERRY, CROP_COUNT } Crop;
typedef enum { CHICKEN, DUCK, COW, PIG, ANIMAL_COUNT } Animal;
typedef enum { AT_CREEK, AT_RIVER, AT_SEA, WATER_COUNT } Water;
typedef enum { NO_BITE, NIBBLE, BITE, PULLING, REELING, LANDED, ESCAPED } FishPhase;
typedef enum {
    VISIT = 1u << 0, PLANTED = 1u << 1, MARKET = 1u << 2, REPAIRED = 1u << 3,
    DELIVERED = 1u << 4, CAUGHT = 1u << 5, HARVESTED = 1u << 6,
    MEMORY = 1u << 7, FOUGHT = 1u << 8, GOAL = 1u << 9, EXPANDED = 1u << 10
} Milestone;

typedef struct { int x, y; } Point;
typedef struct { const wchar_t *name; int price, nights, sale; } CropInfo;
typedef struct { const wchar_t *name; int price; } ShopItem;
typedef struct { unsigned char crop, growth, watered; } Plot;
typedef struct { Point at; int hp; bool warning; } Monster;

typedef struct {
    wchar_t name[NAME_CAP];
    uint32_t rng, milestones;
    int day, minute, cash, stamina, health, can_water, wood, stone, fibre, dew;
    Point player, direction;
    int gender, tool, selected_seed, seeds[CROP_COUNT], crops[CROP_COUNT];
    int fish[WATER_COUNT][3], foods[9], medicines[2], pending, last_income;
    int furniture, memory, goal, visits, last_visit, furniture_day;
    int seed_stock[3][2], animal_stock[3][2];
    bool gentle, finished;
    Tile land[MAP_H][MAP_W];
    Plot plots[MAP_H][MAP_W];
    Monster monsters[MAX_MONSTERS];
} Game;

typedef struct {
    FishPhase phase;
    Water water;
    int phase_ticks, tension, progress, fish;
} Fishing;

extern const CropInfo crop_info[CROP_COUNT];
extern const ShopItem animal_info[ANIMAL_COUNT];
extern const ShopItem food_info[9];
extern const int food_energy[9];
extern const wchar_t *const fish_name[WATER_COUNT][3];
extern const wchar_t *const tool_name[TOOL_COUNT];
extern const wchar_t *const furniture_name[3];
extern const int furniture_price[3];
extern const wchar_t *const weekday[7];

void game_new(Game *game, const wchar_t *name, int gender, bool gentle, uint32_t seed);
Tile game_tile(const Game *game, Point at);
Point game_front(const Game *game);
int game_market_day(const Game *game);
bool game_market_open(const Game *game);
bool game_has(const Game *game, Milestone milestone);
bool game_raining(const Game *game);
void game_advance(Game *game, int minutes);
void game_sleep(Game *game, bool rescued);
void game_grow(Plot *plot, bool rain);
bool game_move(Game *game, int dx, int dy);
const wchar_t *game_tool(Game *game, Fishing *fishing);
const wchar_t *game_tool_at(Game *game, Fishing *fishing, Tile *tile, Plot *plot,
                            Monster *monster, bool can_fight, Tile cleared);
bool game_repair(Game *game);
bool game_visit(Game *game, int memory);
bool game_buy_seed(Game *game, int slot);
bool game_buy_food(Game *game, int item);
bool game_buy_furniture(Game *game, int item);
bool game_buy_medicine(Game *game, int item);
bool game_eat(Game *game, int item);
bool game_medicate(Game *game, int item);
int game_ship(Game *game);
void game_fish_tick(Fishing *fishing, bool reel);
const wchar_t *game_fish_hook(Fishing *fishing);
const wchar_t *game_fish_finish(Game *game, Fishing *fishing);
const wchar_t *game_dodge(Game *game);
bool game_write(const Game *game, FILE *file);
bool game_read(Game *game, FILE *file);

#endif
