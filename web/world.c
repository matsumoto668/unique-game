#include "world.h"

#include <stdlib.h>
#include <string.h>

typedef struct { uint8_t tile, solid; } BaseCell;
typedef struct { Point at, spawn, face; int area, requires; bool door; } WorldExit;
typedef struct { Point at, approach[8]; int approaches, action, requires, actor, from, until; } WorldPoint;
typedef struct { Point at; int requires; uint8_t tile, solid; } WorldChange;
typedef struct {
    int w, h;
    bool indoor;
    const BaseCell *cells;
    const WorldExit *exits;
    int exit_count;
    const WorldPoint *points;
    int point_count;
    const WorldChange *changes;
    int change_count;
} WorldMap;

#include "world_data.inc"

_Static_assert((int)AREA_COUNT == WORLD_MAPS, "Update expanded save compatibility before changing the map set");

enum { COOP, BARN, GLASS, KITCHEN, LIN, CAI, WU, HSU, CHENG, CLINIC_GARDEN, BENCH,
       BASKET, MARK, PARTS, SLUICE, PHOTOS, PORT, WALK, CANOPY, LAMPS, TICKET, SPRING_VISIT,
       FISH_PHOTO, FISH_SPOT, SEED_LETTER, ZINE_PHOTO, ZINE, WINT_END, GROUP_PHOTO, TEA,
       SPRING_SWAP, HARVEST_FEST, FISH_NIGHT_MARKET, WINTER_LIGHT, SOUP };

static bool marked(const Year *year, int flag) { return (year->marks & (UINT64_C(1) << flag)) != 0; }
static void mark(Year *year, int flag) { year->marks |= UINT64_C(1) << flag; }
static bool same(Point a, Point b) { return a.x == b.x && a.y == b.y; }
static int distance(Point a, Point b) { return abs(a.x - b.x) + abs(a.y - b.y); }
static int season(const Game *game) { return ((game->day - 1) / 28) % 4; }
static int local_day(const Game *game) { return (game->day - 1) % 28 + 1; }
static int weekday_id(const Game *game) { return (game->day - 1) % 7 + 1; }
static bool festival(const Game *game, int quarter, int day) { return season(game) == quarter && local_day(game) == day; }

int year_condition(const Year *year, const Game *game, int condition)
{
    switch (condition) {
    case COND_ALWAYS: return 1;
    case COND_REPAIRED: case COND_BRIDGE_REPAIRED: return game_has(game, REPAIRED);
    case COND_BARN_BUILT: return marked(year, BARN);
    case COND_BOARDWALK_BUILT: return marked(year, WALK);
    case COND_BOUGHT_FLORAL_TABLECLOTH: return (game->furniture & 2) != 0;
    case COND_BOUGHT_GLASS_LAMP: return (game->furniture & 4) != 0;
    case COND_BOUGHT_RATTAN_CHAIR: return (game->furniture & 1) != 0;
    case COND_CLINIC_GARDEN_RESTORED: return marked(year, CLINIC_GARDEN);
    case COND_COOP_BUILT: return marked(year, COOP);
    case COND_GLASSHOUSE_BUILT: return marked(year, GLASS);
    case COND_GRANDMA_PRESENT: return season(game) == 0;
    case COND_HARVEST_BANQUET: return festival(game, 2, 22);
    case COND_HEAVY_RAIN: return festival(game, 1, 6) || festival(game, 1, 16);
    case COND_INVITED_CAI: return marked(year, CAI) || game_has(game, CAUGHT);
    case COND_INVITED_CHENG: return marked(year, CHENG) || game_has(game, DELIVERED);
    case COND_INVITED_HSU: return marked(year, HSU) || game_has(game, MARKET);
    case COND_INVITED_LIN: return marked(year, LIN) || game_has(game, VISIT);
    case COND_INVITED_WU: return marked(year, WU) || game_has(game, REPAIRED);
    case COND_KITCHEN_RENOVATED: return marked(year, KITCHEN);
    case COND_LOW_TIDE: return (game->minute / 180 + game->day) % 3 == 1;
    case COND_MARKET_CANOPY_BUILT: return marked(year, CANOPY);
    case COND_MARKET_CLOSED: return !game_market_open(game);
    case COND_NOT_FURNITURE_DAY: return !game_market_open(game) || weekday_id(game) != game->furniture_day;
    case COND_PORT_LAMPS_BUILT: return marked(year, PORT);
    case COND_PUBLIC_BENCH_BUILT: return marked(year, BENCH);
    case COND_SLUICE_REPAIRED: return marked(year, SLUICE);
    case COND_SPRING_SWAP: return festival(game, 0, 21);
    case COND_SUMMER_DAY20: return festival(game, 1, 20);
    case COND_SUMMER_OPEN: return game->day > 28;
    case COND_TRAIL_LAMPS: return marked(year, LAMPS);
    case COND_WINTER_DAY22: return festival(game, 3, 22);
    default: return 0;
    }
}

static const WorldMap *map_of(const Year *year) { return &world_maps[year->area]; }
static bool inside(const WorldMap *map, Point at) { return at.x >= 0 && at.y >= 0 && at.x < map->w && at.y < map->h; }
static int index_of(const WorldMap *map, Point at) { return at.y * map->w + at.x; }
static bool bit_at(const uint8_t *cells, int i) { return (cells[i / 8] & (1u << (i % 8))) != 0; }
static void set_bit(uint8_t *cells, int i) { cells[i / 8] |= (uint8_t)(1u << (i % 8)); }
static int garden(int area) { return area == AREA_FARM ? 0 : area == AREA_GLASSHOUSE_IN ? 1 : -1; }

bool year_removed(const Year *year, Point at)
{
    const WorldMap *map = map_of(year);
    return inside(map, at) && bit_at(year->removed[year->area], index_of(map, at));
}

static BaseCell cell_at(const Year *year, const Game *game, Point at)
{
    const WorldMap *map = map_of(year);
    if (!inside(map, at)) return (BaseCell){BORDER, 1};
    int i = index_of(map, at);
    BaseCell cell = map->cells[i];
    if (year_removed(year, at)) {
        cell.solid = 0;
        cell.tile = year->area == AREA_FARM && at.x >= 8 && at.x <= 14 && at.y >= 7 && at.y <= 13 ? FIELD : GRASS;
    }
    int g = garden(year->area);
    if (g >= 0 && bit_at(year->tilled[g], i)) cell.tile = TILLED;
    for (int j = 0; j < map->change_count; ++j) {
        const WorldChange *change = &map->changes[j];
        if (same(change->at, at) && year_condition(year, game, change->requires))
            cell = (BaseCell){change->tile, change->solid};
    }
    return cell;
}

Point year_front(const Year *year) { return (Point){year->at.x + year->direction.x, year->at.y + year->direction.y}; }

int year_cell(const Year *year, const Game *game, Point at)
{
    BaseCell cell = cell_at(year, game, at);
    int result = (int)cell.tile | ((int)cell.solid << 10);
    int g = garden(year->area);
    if (cell.tile == TILLED && g >= 0) {
        const Plot *plot = &year->gardens[g][index_of(map_of(year), at)];
        bool ripe = plot->crop && plot->growth >= crop_info[plot->crop - 1].nights;
        result |= (plot->crop << 5) | ((plot->watered || (g == 0 && game_raining(game))) << 8) | (ripe << 9) | (plot->growth << 11);
    }
    return result;
}

static void populate_monsters(Year *year, const Game *game)
{
    const WorldMap *map = map_of(year);
    memset(year->monsters, 0, sizeof year->monsters);
    memset(year->creature, 0, sizeof year->creature);
    int slot = 0;
    for (int i = 0; i < map->point_count && slot < MAX_MONSTERS; ++i) {
        const WorldPoint *p = &map->points[i];
        if (p->action != ACT_MONSTER_SPAWN || (game->gentle && slot > 0)) continue;
        int hp = ((year->defeated[year->area] >> slot) & 1) ? 0 : (p->actor == 3 ? 3 : 2);
        year->monsters[slot] = (Monster){p->at, hp, false};
        year->creature[slot++] = (uint8_t)p->actor;
    }
}

static void place(Year *year, const Game *game, int area, Point at, Point facing)
{
    year->area = area;
    year->at = at;
    year->direction = facing;
    populate_monsters(year, game);
}

void year_begin(Year *year, Game *game)
{
    memset(year, 0, sizeof *year);
    year->version = 2;
    const WorldMap *farm = &world_maps[AREA_FARM];
    int available[WORLD_CELLS], total = 0;
    for (int i = 0; i < farm->w * farm->h; ++i)
        if (!farm->cells[i].solid && farm->cells[i].tile == TILLED) available[total++] = i;
    for (int i = 0; i < farm->w * farm->h; ++i)
        if (!farm->cells[i].solid && farm->cells[i].tile == FIELD && i % farm->w >= 8 && i % farm->w <= 14)
            available[total++] = i;
    int slot = 0;
    for (int y = 0; y < MAP_H && slot < total; ++y) for (int x = 0; x < MAP_W && slot < total; ++x) {
        if (game->land[y][x] != TILLED) continue;
        int i = available[slot++];
        set_bit(year->tilled[0], i);
        year->gardens[0][i] = game->plots[y][x];
        game_grow(&year->gardens[0][i], false);
    }
    game->finished = false;
    game->milestones |= EXPANDED;
    game_sleep(game, false);
    place(year, game, AREA_FARMHOUSE_IN, (Point){3, 3}, (Point){0, 1});
}

bool year_valid(const Year *year, const Game *game)
{
    if (year->version != 2 || year->area < 0 || year->area >= AREA_WEEK1 || !inside(map_of(year), year->at) ||
        abs(year->direction.x) + abs(year->direction.y) != 1 || !game_has(game, EXPANDED) || game->day < 9) return false;
    for (int g = 0; g < 2; ++g) for (int i = 0; i < WORLD_CELLS; ++i)
        if (year->gardens[g][i].crop > CROP_COUNT) return false;
    return true;
}

static Monster *monster_at(Year *year, const Game *game, Point at)
{
    if (game->minute >= NIGHT) for (int i = 0; i < MAX_MONSTERS; ++i)
        if (year->monsters[i].hp > 0 && same(year->monsters[i].at, at)) return &year->monsters[i];
    return NULL;
}

static int exit_at(const WorldMap *map, Point at, bool paths)
{
    for (int i = 0; i < map->exit_count; ++i)
        if ((!paths || !map->exits[i].door) && same(map->exits[i].at, at)) return i;
    return -1;
}

int year_enter(Year *year, Game *game, int exit)
{
    const WorldMap *map = map_of(year);
    if (exit < 0 || exit >= map->exit_count) return 0;
    const WorldExit *link = &map->exits[exit];
    if (distance(year->at, link->at) > 1) return 0;
    if (!map->indoor && !year_condition(year, game, link->requires)) return -1;
    place(year, game, link->area, link->spawn, link->face);
    return 1;
}

bool year_move(Year *year, Game *game, int dx, int dy, bool dodge)
{
    if (abs(dx) + abs(dy) != 1 || (dodge && game->stamina < 3)) return false;
    Point next = {year->at.x + dx, year->at.y + dy};
    if (!dodge) year->direction = (Point){dx, dy};
    int exit = exit_at(map_of(year), next, true);
    if (exit >= 0) {
        if (year_enter(year, game, exit) != 1) return false;
    } else {
        if (cell_at(year, game, next).solid || monster_at(year, game, next)) return false;
        year->at = next;
    }
    if (dodge) game->stamina -= 3;
    game_advance(game, 4);
    return true;
}

static bool approach(const WorldPoint *point, Point at)
{
    for (int i = 0; i < point->approaches; ++i) if (same(point->approach[i], at)) return true;
    return false;
}

/* Positive values identify a JSON interaction; negative values identify an exit. */
int year_hint(const Year *year, const Game *game, bool near)
{
    const WorldMap *map = map_of(year);
    Point at = year_front(year);
    int door = exit_at(map, at, false);
    if (door < 0 && near) door = exit_at(map, year->at, false);
    if (door >= 0 && (map->indoor || year_condition(year, game, map->exits[door].requires))) return -door - 1;
    int best = 0, score = 0;
    for (int i = 0; i < map->point_count; ++i) {
        const WorldPoint *p = &map->points[i];
        if (p->action == ACT_MONSTER_SPAWN || p->action == ACT_SPAWN_CLINIC || p->action == ACT_SPAWN) continue;
        int strength = 0;
        if (same(p->at, at) && (approach(p, year->at) || (near && !cell_at(year, game, year->at).solid))) strength = 4;
        if (!strength && approach(p, year->at) && (near || distance(p->at, year->at) <= 1)) strength = 2;
        if (!strength && near && same(year->at, p->at)) strength = 1;
        if (strength > score) { score = strength; best = i + 1; }
    }
    return best ? best : door >= 0 ? -door - 1 : 0;
}

static bool season_crop(int crop, int quarter)
{
    if (crop == WHEAT) return quarter != 3;
    if (crop == STRAWBERRY) return quarter < 2;
    return quarter != 1;
}

static void animals_next(Year *year, int oldday)
{
    if (year->fed[0]) {
        year->animal_goods[CHICKEN] += year->animals[CHICKEN];
        if (oldday % 2) year->animal_goods[DUCK] += year->animals[DUCK];
    }
    if (year->fed[1]) {
        if (oldday % 2) year->animal_goods[COW] += year->animals[COW];
        if (oldday % 7 == 3 || oldday % 7 == 6) year->animal_goods[PIG] += year->animals[PIG];
    }
    year->fed[0] = year->fed[1] = false;
}

void year_end_turn(Year *year, Game *game, int day_before, bool active)
{
    if (game->day == day_before && active && game->minute >= NIGHT) {
        for (int i = 0; i < MAX_MONSTERS; ++i) {
            Monster *mob = &year->monsters[i];
            int gap = distance(mob->at, year->at);
            if (!mob->hp || gap > (marked(year, LAMPS) && year->area == AREA_WOODS ? 2 : 5)) { mob->warning = false; continue; }
            if (gap == 1) {
                if (mob->warning) {
                    int damage = game->gentle ? 8 : 12 + year->creature[i] * 4;
                    game->health = game->health > damage ? game->health - damage : 0;
                }
                mob->warning = !mob->warning;
            } else if (gap >= 2) {
                mob->warning = false;
                Point next = mob->at;
                next.x += (year->at.x > next.x) - (year->at.x < next.x);
                if (same(next, mob->at) || cell_at(year, game, next).solid || monster_at(year, game, next)) {
                    next = mob->at;
                    next.y += (year->at.y > next.y) - (year->at.y < next.y);
                }
                if (!same(next, year->at) && !cell_at(year, game, next).solid && !monster_at(year, game, next)) mob->at = next;
            }
        }
        if (!game->health) game_sleep(game, true);
    }
    if (game->day == day_before) return;
    Game previous = {.day = day_before, .milestones = EXPANDED};
    bool rain = game_raining(&previous);
    for (int g = 0; g < 2; ++g) for (int i = 0; i < WORLD_CELLS; ++i) {
        Plot *plot = &year->gardens[g][i];
        if (g != 0 || !plot->crop || season_crop(plot->crop - 1, season(&previous))) game_grow(plot, !g && rain);
        else plot->watered = 0;
    }
    animals_next(year, day_before);
    memset(year->defeated, 0, sizeof year->defeated);
    if (weekday_id(game) == 1) for (int area = AREA_STATION; area <= AREA_WATERWAY; ++area)
        memset(year->removed[area], 0, sizeof year->removed[area]);
    if (game->stamina == 65 && active) place(year, game, AREA_CLINIC_IN, (Point){4,5}, (Point){0,1});
    else place(year, game, AREA_FARMHOUSE_IN, (Point){3,3}, (Point){0,1});
}

const wchar_t *year_tool(Year *year, Game *game, Fishing *fishing)
{
    Point at = year_front(year);
    const WorldMap *map = map_of(year);
    BaseCell cell = cell_at(year, game, at);
    Tile tile = (Tile)cell.tile;
    int g = garden(year->area);
    int i = inside(map, at) ? index_of(map, at) : -1;
    Plot *plot = g >= 0 && i >= 0 && !cell.solid ? &year->gardens[g][i] : NULL;
    if (game->tool == PLANT && plot && !plot->crop && g == 0 && !season_crop(game->selected_seed, season(game)))
        return L"這種作物此季適合在玻璃棚種植。種子仍在背包裡。";
    if ((!plot || cell.solid) && (tile == FIELD || tile == TILLED)) tile = GRASS;
    Tile before = tile;
    Monster *mob = monster_at(year, game, at);
    bool combat = year->area == AREA_HARBOR || year->area == AREA_WATERWAY || year->area == AREA_WOODS;
    int day = game->day;
    const wchar_t *result = game_tool_at(game, fishing, &tile, plot, mob, combat, GRASS);
    if (i >= 0 && tile != before) {
        if (tile == TILLED && g >= 0) set_bit(year->tilled[g], i);
        if (before == TREE || before == ROCK || before == WEEDS) set_bit(year->removed[year->area], i);
    }
    if (before == TREE && tile != before && (year->upgrade & 2)) { ++game->wood; result = L"加固斧頭取得木材 +5。"; }
    if (plot && plot->watered && before == TILLED && game->tool == WATER && (year->upgrade & 1)) {
        for (int side = -1; side <= 1; side += 2) {
            Point next = {at.x + year->direction.y * side, at.y + year->direction.x * side};
            if (!game->can_water || !inside(map,next) || cell_at(year,game,next).tile != TILLED) continue;
            Plot *neighbor = &year->gardens[g][index_of(map,next)];
            if (!neighbor->crop || neighbor->watered) continue;
            --game->can_water;
            neighbor->watered = 1;
        }
        result = L"升級的澆水壺同時照顧了相鄰作物。";
    }
    if (fishing->phase == NO_BITE && (year->upgrade & 4)) fishing->tension = 55;
    if (mob && !mob->hp) {
        int slot = (int)(mob - year->monsters);
        year->defeated[year->area] |= (uint8_t)(1u << slot);
        if (year->creature[slot] == 2) result = L"蘆影退到草叢。月露 +1。";
        if (year->creature[slot] == 3) result = L"泡泡蟹逃回海裡。月露 +1。";
    }
    year_end_turn(year, game, day, true);
    return result;
}

int year_point_kind(const Year *year, int index)
{
    const WorldMap *map = map_of(year);
    return index >= 0 && index < map->point_count ? map->points[index].action : -1;
}

void year_guest(Year *year, Game *game, int guest)
{
    (void)game;
    if (guest >= 0 && guest <= 4) mark(year, LIN + guest);
}

static const wchar_t *fish_at(Game *game, Fishing *fishing, Tile water)
{
    int tool = game->tool;
    game->tool = ROD;
    const wchar_t *response = game_tool_at(game, fishing, &water, NULL, NULL, false, GRASS);
    game->tool = tool;
    return response;
}

static const wchar_t *finish_project(Year *year, Game *game);

const wchar_t *year_event(Year *year, Game *game, int index, Fishing *fishing)
{
    const WorldMap *map = map_of(year);
    if (index < 0 || index >= map->point_count) return L"找不到互動點。";
    const WorldPoint *point = &map->points[index];
    if (!year_condition(year, game, point->requires)) return L"潮水還沒退。查看日記上的潮汐，晚一點再來。";
    if (point->until && (game->minute < point->from || game->minute >= point->until)) return L"現在還沒開放。從日記查看營業時間。";
    switch (point->action) {
    case ACT_FISH_CREEK: return fish_at(game, fishing, CREEK);
    case ACT_FISH_RIVER: case ACT_FISH_DEEP_POOL: return fish_at(game, fishing, RIVER);
    case ACT_FISH_SEA: return fish_at(game, fishing, SEA);
    case ACT_FISH_MOON_SNAPPER: {
        const wchar_t *notice = fish_at(game, fishing, SEA);
        if (fishing->phase == NO_BITE && season(game) == 2 && game->minute >= NIGHT) fishing->fish = 2;
        return notice;
    }
    case ACT_FARM_REFILL: game->can_water = 12; return L"從水泵裝滿了水。";
    case ACT_FARM_GLASSHOUSE: return L"棚裡的土可以跨季種植。照平常用工具播種、澆水。";
    case ACT_FARM_EGG: case ACT_FARM_MILK: {
        int first = point->action == ACT_FARM_EGG ? 0 : 2, sum = 0;
        for (int i = first; i < first + 2; ++i) {
            sum += year->animal_goods[i];
            year->goods[i] += year->animal_goods[i];
            year->animal_goods[i] = 0;
        }
        return sum ? L"收好今天的農牧產品。可帶到農舍旁出貨箱。" : L"今天的收穫還沒準備好。餵過飼料，明早再來。";
    }
    case ACT_QUEST_FLOOD_BASKET:
        if (game->day < 29) return L"水順著河岸流下去。夏天雨大時，大家會來檢查橋墩。";
        mark(year, BASKET);
        return L"明珠的菜籃卡在橋墩下。裡面有張水門草圖，沿林地往上游找水門和零件。";
    case ACT_QUEST_SLUICE_MARK:
        mark(year, MARK);
        return L"石邊刻著海生伯父親留下的水位記號。已抄進日記。";
    case ACT_QUEST_SLUICE_PARTS:
        mark(year, PARTS);
        return L"找到可以重裝的舊水門零件。帶到淤塞處，再看看怎麼清理。";
    case ACT_QUEST_CLEAR_SLUICE:
        if (marked(year, SLUICE)) return L"清過的水道流得很順，河邊的捷徑已開。";
        if (!marked(year, MARK) || !marked(year, PARTS)) return L"先去查看舊水位記號和水門零件。";
        mark(year, SLUICE);
        game->cash += 80;
        game_advance(game, 60);
        return L"水門清通了。河邊捷徑已開，鎮長給了 80 元修繕費。";
    case ACT_EVENT_MAYOR_AND_FISHER_GATE:
        return marked(year, MARK) ? L"鎮長和海生在水門旁比對記號。「這裡跟你阿嫲畫的一樣。」" : L"先找水位記號，再跟鎮長和海生談。";
    case ACT_EVENT_AUTUMN_PHOTO_MENU: case ACT_EVENT_PHOTOS:
        if (game->day < 57) return L"展板還空了一角。阿嫲說秋天會寄老照片回來。";
        if (marked(year, PHOTOS)) return L"老照片已收進日記。去鎮長別墅商量想先做哪項工程。";
        mark(year, PHOTOS);
        return L"春枝、海生和小滿一起在照片上認出舊橋、水門和市場。工程選項已在別墅開放。";
    case ACT_EVENT_PUBLIC_WORKS_MATERIAL: return finish_project(year, game);
    case ACT_EVENT_VILLA_GROUP_PHOTO:
        if (!marked(year, PORT) && !marked(year, WALK) && !marked(year, CANOPY)) return L"等第一項工程完工，大家要在這裡拍合照。";
        mark(year, GROUP_PHOTO);
        return L"鎮長請你站在前排。合照收進日記，阿嫲也有一張。";
    case ACT_EVENT_TICKET_DRAWER:
        if (game->day < 13) return L"桌子的抽屜卡住了。等春中再跟明珠一起看看。";
        mark(year, TICKET);
        return L"抽屜裡有阿嫲的舊車票。她說第一次領薪水買了雙好看、很難走的皮鞋。";
    case ACT_EVENT_GRANDMA_SPRING_VISIT:
        if (season(game) != 0 || local_day(game) < 22) return L"春季最後一週，阿嫲想到農舍門廊坐坐。";
        if (!marked(year, SPRING_VISIT)) ++game->visits;
        mark(year, SPRING_VISIT);
        mark(year, TICKET);
        return L"阿嫲來看看了。她聽你講田裡的事，把一本舊日記放在桌上。";
    case ACT_EVENT_GRANDMA_WINTER:
        if (season(game) != 3 || local_day(game) < 22) return L"冬至前，阿嫲還在外地休養。她說到時會回來。";
        return L"阿嫲在港邊留了一個位子，請你讀一段春天的日記。";
    case ACT_EVENT_FINISH_YEAR:
        if (game->day < 106) return L"到冬至點燈時，再到這裡寫下今年的最後一行。";
        mark(year, WINT_END);
        return L"阿嫲陪你看港口亮起來。你把想記住的事寫進日記，等另一個春天。";
    case ACT_EVENT_GRANDMA_PARCEL:
        if (local_day(game) < 22) return L"末班高鐵會在季末送來阿嫲託人帶的包裹。";
        if (year->last_parcel == (game->day - 1) / 28 + 1) return L"這一季的包裹已領過。";
        year->last_parcel = (game->day - 1) / 28 + 1;
        game->seeds[season(game) == 1 ? STRAWBERRY : CARROT] += 3;
        return L"包裹裡有三包種子和一封信。阿嫲還用報紙包好了。";
    case ACT_EVENT_CLINIC_GARDEN:
        mark(year, LIN);
        if (marked(year, CLINIC_GARDEN)) return L"菜圃整理好了。惠真在林家留了一碗湯。";
        if (!game->crops[CABBAGE] || !game->crops[CARROT]) return L"惠真想種回這畦菜。帶一顆高麗菜和一根胡蘿蔔幫忙吧。";
        --game->crops[CABBAGE]; --game->crops[CARROT]; mark(year, CLINIC_GARDEN); year->recipes |= 1;
        return L"診所菜圃復原，獲得胡蘿蔔湯食譜。";
    case ACT_EVENT_GRANDMA_TEA:
        mark(year, TEA); mark(year, LIN);
        return L"惠真讓你挑茶葉。阿嫲喝了第一口，說今天這壺有味道。";
    case ACT_EVENT_LIN_SOUP:
        if (!marked(year, CLINIC_GARDEN)) return L"惠真準備的湯要等菜圃整理好。";
        if (!marked(year, SOUP)) { mark(year, SOUP); ++game->foods[0]; }
        return L"惠真請你留下喝一碗湯，讓你帶一份補給回去。";
    case ACT_EVENT_FISHERS_PHOTO:
        mark(year, CAI); mark(year, FISH_PHOTO);
        return L"你在受潮的照片裡認出碼頭。海生讓你到鎮河看看阿嫲舊釣位。";
    case ACT_EVENT_OLD_FISHING_SPOT:
        if (!marked(year, FISH_PHOTO)) return L"石頭磨得很平。可以去找海生伯聊聊這一帶。";
        if (!marked(year, FISH_SPOT)) { mark(year, FISH_SPOT); year->upgrade |= 4; }
        return L"海生把釣位標進日記，也送你一捲更耐拉的線。";
    case ACT_EVENT_SEED_FRIENDSHIP: mark(year, HSU); return L"春枝邀你去看阿嫲當年寫的種子交換信。";
    case ACT_EVENT_SEED_LETTER: mark(year, SEED_LETTER); return L"兩人每年都在比草莓。把一顆自己種的草莓帶去市場。";
    case ACT_EVENT_SEED_TASTING:
        if (!marked(year, SEED_LETTER)) return L"先去許家看看阿嫲的舊信。";
        if (!game->crops[STRAWBERRY]) return L"春枝想請大家試吃一顆你種的草莓。";
        --game->crops[STRAWBERRY]; game->seeds[STRAWBERRY] += 3;
        return L"大家各嘗了一口。春枝送你三包留種。";
    case ACT_EVENT_ZINE_DRAFT: case ACT_EVENT_ZINE_LAYOUT:
        mark(year, CHENG);
        return L"小滿想拍一張河岸照片放進小誌。到鎮河草岸找拍攝點。";
    case ACT_EVENT_ZINE_PHOTO_RIVER: mark(year, CHENG); mark(year, ZINE_PHOTO); return L"河岸照片完成了，冬至到 67 旁領小誌。";
    case ACT_EVENT_ZINE_ISSUE:
        if (!marked(year, ZINE_PHOTO) || game->day < 106) return L"小誌還在排版。冬至前想再加一張河岸照片。";
        mark(year, ZINE); return L"拿到《新月鎮小誌》第一期。內頁是你拍的河岸。";
    case ACT_EVENT_PUBLIC_BENCH_MATERIAL: case ACT_EVENT_PUBLIC_BENCH:
        mark(year, WU);
        if (marked(year, BENCH)) return L"長凳完工了。坐下來會聽到居民聊天。";
        if (game->wood < 6) return L"明珠請你帶 6 份木材，做一張大家能坐的長凳。";
        game->wood -= 6; mark(year, BENCH);
        return L"新長凳放到廣場了，明珠也送來一張家用小凳。";
    case ACT_EVENT_BRIDGE_LIGHT:
        if (marked(year, LAMPS)) return L"林間路燈已亮著。入夜時泥團會離燈遠一點。";
        if (!game_has(game, REPAIRED) || game->dew < 2) return L"修好橋後，再帶 2 份月露來，就能點亮夜路。";
        game->dew -= 2; mark(year, LAMPS); return L"裝好了溪橋路燈。";
    case ACT_FESTIVAL_SPRING_SWAP:
        if (!festival(game, 0, 21)) return L"春季第 21 天是春苗交換日。";
        if (marked(year, SPRING_SWAP)) return L"今年已交換過春苗。";
        if (!game->crops[WHEAT] && !year->samples) return L"拿一把小麥或一件採集品來交換。";
        if (game->crops[WHEAT]) --game->crops[WHEAT]; else --year->samples;
        mark(year, SPRING_SWAP); game->seeds[CARROT] += 4; return L"換到四包胡蘿蔔種子及一只小花盆。";
    case ACT_FESTIVAL_NIGHT_MARKET:
        if (!festival(game, 1, 20) || game->minute < 1020) return L"夏季第 20 天 17:00 後開河岸晚市。";
        if (!marked(year, FISH_NIGHT_MARKET)) { mark(year, FISH_NIGHT_MARKET); ++game->foods[6]; }
        return L"晚市攤販送你一瓶冬瓜茶。河邊亮著一排小燈。";
    case ACT_FESTIVAL_HARVEST_BANQUET:
        if (!festival(game, 2, 22)) return L"秋季第 22 天舉辦收成宴。帶農產、採集品或魚來共餐。";
        if (year->last_harvest_festival == (game->day - 1) / 112 + 1) return L"今年的料理已端上桌了。";
        for (int i = 0; i < CROP_COUNT + 1; ++i) {
            int *stock = i == CROP_COUNT ? &year->samples : &game->crops[i];
            if (!*stock) continue;
            --*stock; year->last_harvest_festival = (game->day - 1) / 112 + 1; mark(year, HARVEST_FEST);
            game->cash += 50; return L"你的食材上桌了。大家把 50 元採買費退給你，玻璃棚也開放建造。";
        }
        for (int w = 0; w < WATER_COUNT; ++w) for (int i = 0; i < 3; ++i) if (game->fish[w][i]) {
            --game->fish[w][i]; year->last_harvest_festival = (game->day - 1) / 112 + 1; mark(year, HARVEST_FEST);
            game->cash += 50; return L"海生把魚端上了桌。收到 50 元與玻璃棚的建造消息。";
        }
        return L"背包裡還沒有可以上桌的食材。";
    case ACT_FESTIVAL_WINTER_LIGHTING:
        if (!festival(game, 3, 22)) return L"冬季第 22 天，大家會點亮港邊的燈。";
        mark(year, WINTER_LIGHT); return L"燈沿著海岸一盞盞亮了起來。阿嫲在旁邊的位置等你。";
    case ACT_FORAGE_IRON_SIGN: case ACT_FORAGE_MOON_DEW: case ACT_FORAGE_RIVER: case ACT_FORAGE_SHORE:
    case ACT_FORAGE_STONE: case ACT_FORAGE_TIDEPOOL: case ACT_FORAGE_WOODLAND:
        if (year->last_forage[year->area] == game->day) return L"今天這一區已經採過，明天再來。";
        year->last_forage[year->area] = game->day;
        if (point->action == ACT_FORAGE_IRON_SIGN) { ++year->relics; return L"找到一面舊鐵牌，可交到別墅展櫃。"; }
        if (point->action == ACT_FORAGE_STONE) { game->stone += 4; return L"採到石料 +4。"; }
        if (point->action == ACT_FORAGE_MOON_DEW || point->action == ACT_FORAGE_TIDEPOOL) ++game->dew;
        ++year->samples; return L"採集品放進背包，可以交換、出貨，或留著參加季節活動。";
    case ACT_NPC_FISHER: mark(year, CAI); return L"海生伯說等浮標沉下去再拉。早餐後可以到港邊找他。";
    case ACT_NPC_VISITOR: return L"旅人說第一次來，想去有風吹得很遠的地方。你替他指了港邊。";
    default: break;
    }
    if (point->action == ACT_EVENT_SEA_VIEW) return L"站在前廊，遠遠就能看到港口的防波堤。";
    if (point->action == ACT_EVENT_PORCH_SHELTER) return L"下雨時鎮長把前廊留給大家躲雨。";
    if (point->action == ACT_SCENE_STATION_ARRIVAL) return L"你記得鎮長在這裡交給你鑰匙。月台上仍能聞到田裏的風。";
    if (point->action == ACT_SCENE_ARRIVAL_REST) return L"鎮長以前送你來這裡。阿嫲春天會在隔壁休養。";
    if (point->action == ACT_INVENTORY_TOOLS) return L"工具都好好收在背包裡。用 1–8 選擇你要拿哪一件。";
    return L"這裡留著居民生活過的痕跡。";
}

static bool spend(Game *game, int wood, int stone, int cash)
{
    if (game->wood < wood || game->stone < stone || game->cash < cash) return false;
    game->wood -= wood; game->stone -= stone; game->cash -= cash;
    return true;
}

static const wchar_t *finish_project(Year *year, Game *game)
{
    if (!year->project) return L"去別墅一樓選擇工程，之後再來這裡交材料。";
    int flag = PORT + year->project - 1;
    if (marked(year, flag)) return L"這項工程已完工，可以到別墅選下一項。";
    if (!spend(game, 12, 8, 0)) return L"還需要 12 份木材和 8 份石料。可在林地及舊水道採集。";
    mark(year, flag);
    return L"修繕完成，地圖已更新。鎮長在前廊安排了一張團體照。";
}

const wchar_t *year_choice(Year *year, Game *game, int kind, int item)
{
    if (kind == 0) {
        if (item < 0 || item > 3) return L"找不到這項工程。";
        static const int flags[] = {COOP, BARN, GLASS, KITCHEN};
        static const int costs[][3] = {{40,20,220},{65,40,460},{50,25,650},{20,10,280}};
        if (marked(year, flags[item])) return L"已經建好了。";
        if (item == 2 && ((!marked(year, HARVEST_FEST) && game->day < 84) || year->samples < 6))
            return L"收成宴後開放玻璃棚。還需 6 份可製成日曬玻璃的採集品。";
        if (!spend(game, costs[item][0], costs[item][1], costs[item][2])) return L"材料或金額還不夠。";
        if (item == 2) year->samples -= 6;
        mark(year, flags[item]);
        return L"明珠把工程做好了。新的空間可使用。";
    }
    if (kind == 1) {
        int slot = game_market_day(game);
        if (!game_market_open(game) || slot < 0 || item < 0 || item >= 2) return L"等動物攤開市再來。";
        int animal = game->animal_stock[slot][item], first = animal < 2 ? 0 : 2;
        if (!marked(year, animal < 2 ? COOP : BARN)) return L"先在農場請明珠蓋好動物的屋舍。";
        if (year->animals[first] + year->animals[first + 1] >= 2) return L"這間屋舍的兩個位置都滿了。";
        if (!spend(game, 0, 0, animal_info[animal].price)) return L"錢包裡的錢還不夠。";
        ++year->animals[animal]; return L"動物已送到農場，今天記得餵飼料。";
    }
    if (kind == 2) {
        if (item < 0 || item > 1 || year->animals[item * 2] + year->animals[item * 2 + 1] == 0) return L"屋舍目前還沒有動物。";
        if (year->fed[item]) return L"今天已經餵過飼料。";
        if (year->feed[item]) --year->feed[item];
        else if (game->fibre) --game->fibre;
        else if (!spend(game, 0, 0, 10)) return L"可先割一些草，或存 10 元買飼料。";
        year->fed[item] = true;
        return L"餵好了。明早來看看有沒有農產品。";
    }
    if (kind == 3) {
        if (item < 1 || item > 3 || !marked(year, PHOTOS)) return L"秋天先到市場辨認阿嫲寄來的照片。";
        if (marked(year, PORT + item - 1)) return L"這項工程已完成。";
        year->project = item; return L"選好了。準備 12 木材、8 石料到別墅前廊交給鎮長。";
    }
    if (kind == 4) {
        if (!marked(year, KITCHEN)) return L"先請明珠整修廚房。";
        if (item < 0 || item > 2) return L"沒有這道料理。";
        int crop = item == 0 ? CARROT : item == 1 ? CABBAGE : STRAWBERRY;
        int extra = item == 1 ? CHICKEN : COW;
        if (!game->crops[crop] || (item && !year->goods[extra])) return L"缺食材。收好作物和新鮮農牧產品再來。";
        --game->crops[crop];
        if (item) --year->goods[extra];
        int recovery = item == 0 ? 25 : item == 1 ? 35 : 30;
        game->stamina = game->stamina + recovery > 100 ? 100 : game->stamina + recovery;
        return L"煮好並吃下了。體力恢復。";
    }
    if (kind == 5) {
        if (item < 0 || item > 2) return L"找不到這件工具。";
        if (year->upgrade & (1 << item)) return L"這件工具已經升級。";
        if (!game_has(game, HARVESTED) || !spend(game, 5, 4, 85)) return L"第一次收成後，帶 5 木材、4 石料和 85 元來升級。";
        year->upgrade |= 1 << item; return L"工具已升級。";
    }
    if (kind == 6) {
        if (!year->relics) return L"上游能找到舊鐵牌，帶來可以補充小展櫃的收藏。";
        game->cash += year->relics * 25; year->relics = 0;
        return L"收藏交給鎮長，也收到一筆採集研究費。";
    }
    return L"這個選擇目前無法使用。";
}
