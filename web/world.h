#ifndef NEW_MOON_WORLD_H
#define NEW_MOON_WORLD_H

#include "../game.h"

enum { WORLD_MAPS = 25, WORLD_CELLS = 540, WORLD_BYTES = (WORLD_CELLS + 7) / 8 };

typedef struct {
    uint32_t version;
    int area;
    Point at, direction;
    uint64_t marks;
    Plot gardens[2][WORLD_CELLS];
    uint8_t tilled[2][WORLD_BYTES], removed[WORLD_MAPS][WORLD_BYTES];
    uint8_t defeated[WORLD_MAPS];
    Monster monsters[MAX_MONSTERS];
    uint8_t creature[MAX_MONSTERS];
    int animals[ANIMAL_COUNT], animal_goods[ANIMAL_COUNT], goods[ANIMAL_COUNT];
    int feed[2], relics, samples, recipes, upgrade, project;
    int last_forage[WORLD_MAPS];
    int last_parcel, last_harvest_festival;
    bool fed[2];
} Year;

void year_begin(Year *year, Game *game);
bool year_valid(const Year *year, const Game *game);
Point year_front(const Year *year);
int year_condition(const Year *year, const Game *game, int condition);
int year_cell(const Year *year, const Game *game, Point at);
bool year_removed(const Year *year, Point at);
bool year_move(Year *year, Game *game, int dx, int dy, bool dodge);
int year_hint(const Year *year, const Game *game, bool near);
int year_enter(Year *year, Game *game, int exit);
void year_end_turn(Year *year, Game *game, int day_before, bool active);
const wchar_t *year_tool(Year *year, Game *game, Fishing *fishing);
int year_point_kind(const Year *year, int index);
const wchar_t *year_event(Year *year, Game *game, int index, Fishing *fishing);
const wchar_t *year_choice(Year *year, Game *game, int kind, int item);
void year_guest(Year *year, Game *game, int guest);

#endif
