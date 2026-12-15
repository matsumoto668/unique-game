#include "game.h"

#include <stdlib.h>
#include <string.h>

const CropInfo crop_info[CROP_COUNT] = {
    {L"小麥", 12, 4, 28}, {L"高麗菜", 25, 6, 60},
    {L"胡蘿蔔", 18, 4, 40}, {L"草莓", 45, 7, 36}
};
const ShopItem animal_info[ANIMAL_COUNT] = {
    {L"雞", 220}, {L"鴨", 280}, {L"牛", 680}, {L"豬", 820}
};
const ShopItem food_info[9] = {
    {L"照燒雞便當", 38}, {L"炙燒雙拼便當", 51}, {L"雞排咖哩便當", 58},
    {L"椒鹽雞排便當", 65}, {L"醬燒雞鹹豬肉便當", 73},
    {L"無糖綠茶", 10}, {L"冬瓜茶", 17}, {L"鮮奶", 23}, {L"罐裝咖啡", 24}
};
const int food_energy[9] = {35, 45, 50, 55, 60, 8, 15, 20, 10};
const wchar_t *const fish_name[WATER_COUNT][3] = {
    {L"溪蝦", L"苦花", L"銀背魚"}, {L"鯽魚", L"鯉魚", L"斑紋鱸"},
    {L"竹筴魚", L"花枝", L"月紋鯛"}
};
static const int fish_value[WATER_COUNT][3] = {{16, 22, 31}, {23, 30, 38}, {29, 36, 50}};
const wchar_t *const tool_name[TOOL_COUNT] = {
    L"鋤頭", L"種子", L"澆水壺", L"斧頭", L"十字鎬", L"鐮刀", L"釣竿", L"舊劍"
};
const wchar_t *const weekday[7] = {L"週一", L"週二", L"週三", L"週四", L"週五", L"週六", L"週日"};
const wchar_t *const furniture_name[3] = {L"藤椅", L"花布桌巾", L"玻璃桌燈"};
const int furniture_price[3] = {45, 32, 50};

static int bound(int value, int min, int max)
{
    if (value < min) return min;
    return value > max ? max : value;
}

static unsigned roll(Game *game, unsigned limit)
{
    uint32_t value = game->rng;
    value ^= value << 13;
    value ^= value >> 17;
    value ^= value << 5;
    game->rng = value;
    return value % limit;
}

static bool inside(Point at)
{
    return at.x >= 0 && at.x < MAP_W && at.y >= 0 && at.y < MAP_H;
}

static int distance(Point a, Point b)
{
    return abs(a.x - b.x) + abs(a.y - b.y);
}

static void market_stock(Game *game, int stock[3][2])
{
    int order[] = {0, 1, 2, 3};
    for (int i = 3; i > 0; --i) {
        int j = (int)roll(game, (unsigned)i + 1);
        int swap = order[i];
        order[i] = order[j];
        order[j] = swap;
    }
    for (int i = 0; i < 4; ++i) stock[i / 2][i % 2] = order[i];
    stock[2][0] = (int)roll(game, 4);
    stock[2][1] = (stock[2][0] + 1 + (int)roll(game, 3)) % 4;
}

static void make_map(Game *game)
{
    for (int y = 0; y < MAP_H; ++y) {
        for (int x = 0; x < MAP_W; ++x) {
            Tile tile = GRASS;
            if (x == 0 || x == MAP_W - 1 || y == 0 || y == MAP_H - 1) tile = BORDER;
            else if (x >= 21 && y >= 13) tile = SEA;
            else if (x >= 23 && y >= 9) tile = RIVER;
            else if (y == 9 || y == 11 || y == 12) tile = PATH;
            else if (x >= 12 && y == 8) tile = BORDER;
            else if (x == 11 && y < 9) tile = CREEK;
            else if (x >= 2 && x <= 9 && y >= 4 && y <= 7) tile = FIELD;
            else if (x >= 2 && x <= 5 && (y == 1 || y == 2)) tile = HOUSE;
            game->land[y][x] = tile;
        }
    }
    for (int y = 4; y <= 5; ++y)
        for (int x = 3; x <= 5; ++x) game->land[y][x] = TILLED;

    static const Point trees[] = {{7,2},{9,2},{9,4},{2,6},{8,7},{13,2},{16,2},{19,2},{22,2},{24,4},{15,5},{18,6},{22,6}};
    static const Point rocks[] = {{8,4},{8,6},{9,6},{16,4},{21,5}};
    static const Point grasses[] = {{6,4},{6,6},{7,5},{2,7},{10,5},{15,3},{20,6}};
    for (size_t i = 0; i < sizeof trees / sizeof *trees; ++i) game->land[trees[i].y][trees[i].x] = TREE;
    for (size_t i = 0; i < sizeof rocks / sizeof *rocks; ++i) game->land[rocks[i].y][rocks[i].x] = ROCK;
    for (size_t i = 0; i < sizeof grasses / sizeof *grasses; ++i) game->land[grasses[i].y][grasses[i].x] = WEEDS;

    game->land[3][3] = DOOR;
    game->land[3][5] = BOX;
    game->land[6][10] = CARPENTER;
    game->land[7][11] = BROKEN;
    game->land[9][11] = BRIDGE;
    game->land[10][3] = NOTICE;
    game->land[10][5] = SEED_STALL;
    game->land[10][7] = ANIMAL_STALL;
    game->land[10][9] = FURNITURE_STALL;
    game->land[10][13] = CLINIC;
    game->land[10][15] = REST_HOUSE;
    game->land[10][18] = STORE;
    game->land[11][22] = FISHER;
}

static void reset_monsters(Game *game)
{
    game->monsters[0] = (Monster){{14, 7}, 2, false};
    game->monsters[1] = (Monster){{18, 4}, 2, false};
    game->monsters[2] = (Monster){{22, 5}, 2, false};
    if (game->gentle) game->monsters[1].hp = game->monsters[2].hp = 0;
}

void game_new(Game *game, const wchar_t *name, int gender, bool gentle, uint32_t seed)
{
    *game = (Game){0};
    wcsncpy(game->name, name[0] ? name : L"小安", NAME_CAP - 1);
    game->rng = seed ? seed : 11027u;
    game->gender = gender;
    game->gentle = gentle;
    game->day = FIRST_DAY;
    game->minute = 16 * 60;
    game->cash = 120;
    game->stamina = game->health = 100;
    game->can_water = 12;
    game->seeds[WHEAT] = 6;
    game->tool = PLANT;
    game->player = (Point){15, 9};
    game->direction = (Point){0, 1};
    game->furniture_day = 3 + (int)roll(game, 3);
    market_stock(game, game->seed_stock);
    market_stock(game, game->animal_stock);
    make_map(game);
    reset_monsters(game);
}

Tile game_tile(const Game *game, Point at)
{
    return inside(at) ? game->land[at.y][at.x] : BORDER;
}

Point game_front(const Game *game)
{
    return (Point){game->player.x + game->direction.x, game->player.y + game->direction.y};
}

bool game_has(const Game *game, Milestone milestone)
{
    return (game->milestones & (uint32_t)milestone) != 0;
}

int game_market_day(const Game *game)
{
    int day = (game->day - 1) % 7 + 1;
    return day >= 3 && day <= 5 ? day - 3 : -1;
}
bool game_market_open(const Game *game) { return game_market_day(game) >= 0 && game->minute >= 540 && game->minute < 960; }
bool game_raining(const Game *game)
{
    if (!game_has(game, EXPANDED)) return game->day == 5;
    int local = (game->day - 1) % 28 + 1;
    return game->day % 6 == 5 || (((game->day - 1) / 28) % 4 == 1 && (local == 6 || local == 16));
}

static bool walkable(Tile tile)
{
    return tile == GRASS || tile == FIELD || tile == TILLED || tile == PATH ||
           tile == BRIDGE || tile == DOOR || tile == WEEDS;
}

void game_grow(Plot *plot, bool rain)
{
    if (!plot->crop) return;
    if ((plot->watered || rain) && plot->growth < crop_info[plot->crop - 1].nights) ++plot->growth;
    plot->watered = 0;
}

void game_sleep(Game *game, bool rescued)
{
    if (game->finished) return;
    bool expanded = game_has(game, EXPANDED);
    if (game->day == LAST_DAY && !expanded) {
        game->finished = true;
        return;
    }
    for (int y = 0; y < MAP_H; ++y) {
        for (int x = 0; x < MAP_W; ++x) {
            if (!expanded) game_grow(&game->plots[y][x], game_raining(game));
        }
    }
    ++game->day;
    game->minute = 360;
    game->stamina = rescued ? 65 : 100;
    game->health = 100;
    game->player = (Point){3, 3};
    game->direction = (Point){0, 1};
    game->last_income = game->pending;
    game->cash += game->pending;
    game->pending = 0;
    if (expanded && (game->day - 1) % 7 == 0) {
        game->furniture_day = 3 + (int)roll(game, 3);
        market_stock(game, game->seed_stock);
        market_stock(game, game->animal_stock);
    }
    reset_monsters(game);
}

static Monster *monster_at(Game *game, Point at)
{
    for (int i = 0; i < MAX_MONSTERS; ++i)
        if (game->monsters[i].hp && distance(game->monsters[i].at, at) == 0) return &game->monsters[i];
    return NULL;
}

static bool dark_area(Point at) { return at.x >= 12 && at.y > 0 && at.y < 8; }

static void monsters_act(Game *game)
{
    if (game->minute < NIGHT || !dark_area(game->player)) {
        for (int i = 0; i < MAX_MONSTERS; ++i) game->monsters[i].warning = false;
        return;
    }
    for (int i = 0; i < MAX_MONSTERS; ++i) {
        Monster *monster = &game->monsters[i];
        int gap = distance(monster->at, game->player);
        if (!monster->hp || gap > 5) continue;
        if (gap == 1) {
            if (monster->warning) game->health = bound(game->health - (game->gentle ? 8 : 18), 0, 100);
            monster->warning = !monster->warning;
            continue;
        }
        monster->warning = false;
        Point options[2] = {monster->at, monster->at};
        options[0].x += (game->player.x > monster->at.x) - (game->player.x < monster->at.x);
        options[1].y += (game->player.y > monster->at.y) - (game->player.y < monster->at.y);
        for (int j = 0; j < 2; ++j) {
            Point next = options[j];
            if (!dark_area(next) || !walkable(game_tile(game, next)) || monster_at(game, next)) continue;
            monster->at = next;
            break;
        }
    }
}

void game_advance(Game *game, int minutes)
{
    if (game->finished) return;
    game->minute += minutes;
    if (!game_has(game, EXPANDED)) monsters_act(game);
    if (game->minute >= LAST_HOUR || !game->health) game_sleep(game, true);
}

bool game_move(Game *game, int dx, int dy)
{
    if (game->finished || abs(dx) + abs(dy) != 1) return false;
    game->direction = (Point){dx, dy};
    Point next = game_front(game);
    if (!walkable(game_tile(game, next)) || (game->minute >= NIGHT && monster_at(game, next))) return false;
    game->player = next;
    game_advance(game, 4);
    return true;
}

const wchar_t *game_dodge(Game *game)
{
    Point old = game->player;
    if (game->stamina < 3) return L"體力不足，先休息一下。";
    if (!game_move(game, -game->direction.x, -game->direction.y)) return L"後方沒有能閃避的位置。";
    if (distance(old, game->player) == 1) {
        game->stamina -= 3;
        game->direction.x = -game->direction.x;
        game->direction.y = -game->direction.y;
    }
    return L"往後閃了一步。";
}

static void spend_action(Game *game, int stamina, int minutes)
{
    game->stamina = bound(game->stamina - stamina, 0, 100);
    game_advance(game, minutes);
}

static const wchar_t *harvest(Game *game, Plot *plot)
{
    if (!plot->crop) return NULL;
    int crop = plot->crop - 1;
    if (plot->growth < crop_info[crop].nights) return NULL;
    ++game->crops[crop];
    *plot = crop == STRAWBERRY ? (Plot){STRAWBERRY + 1, 4, 0} : (Plot){0};
    game->milestones |= HARVESTED;
    game_advance(game, 5);
    return L"收成放進背包了。到農舍旁的出貨箱可一次出貨。";
}

const wchar_t *game_tool_at(Game *game, Fishing *fishing, Tile *ground, Plot *plot,
                            Monster *monster, bool can_fight, Tile cleared)
{
    if (game->finished) return L"這一週已經寫進日記。";
    Tile tile = *ground;
    bool wet = tile == CREEK || tile == RIVER || tile == SEA;
    if (wet && game->tool == WATER) {
        game->can_water = 12;
        game_advance(game, 4);
        return L"澆水壺裝滿了。";
    }
    if (game->stamina < 4) return L"體力不足。吃點東西，或回家睡覺。";
    if (tile == TILLED && plot && game->tool != SWORD && game->tool != ROD) {
        const wchar_t *picked = harvest(game, plot);
        if (picked) return picked;
        if (game->tool == PLANT && !plot->crop) {
            int crop = game->selected_seed;
            if (!game->seeds[crop]) return L"這種種子用完了。按 Q 換種子。";
            --game->seeds[crop];
            plot->crop = (unsigned char)(crop + 1);
            game->milestones |= PLANTED;
            spend_action(game, 1, 7);
            return L"種好了。選澆水壺朝這一格澆水。";
        }
        if (game->tool == WATER && plot->crop && !plot->watered) {
            if (!game->can_water) return L"水壺空了。去溪邊補水。";
            --game->can_water;
            plot->watered = 1;
            spend_action(game, 2, 7);
            return L"澆過的作物會在今晚長大。";
        }
        return plot->crop ? (plot->watered ? L"這格今天已經澆過水。" : L"作物還在長。") : L"這格已整好，可以播種。";
    }
    if (game->tool == HOE && tile == FIELD) {
        *ground = TILLED;
        spend_action(game, 3, 10);
        return L"翻好了土。選種子就能播種。";
    }
    if ((game->tool == AXE && tile == TREE) || (game->tool == PICK && tile == ROCK) ||
        (game->tool == SICKLE && tile == WEEDS)) {
        if (tile == TREE) game->wood += 4;
        if (tile == ROCK) game->stone += 2;
        if (tile == WEEDS) ++game->fibre;
        *ground = cleared;
        spend_action(game, 4, 12);
        return tile == TREE ? L"木材 +4" : tile == ROCK ? L"石料 +2" : L"纖維 +1";
    }
    if (game->tool == ROD && wet) {
        Water water = tile == CREEK ? AT_CREEK : tile == RIVER ? AT_RIVER : AT_SEA;
        int catch_type = (int)roll(game, 100);
        int fish = catch_type < 52 ? 0 : catch_type < 85 ? 1 : 2;
        *fishing = (Fishing){NO_BITE, water, 8 + (int)roll(game, 9), 45, 0, fish};
        game->stamina -= 4;
        return L"等浮標沉下去，再按空白鍵提竿。";
    }
    if (game->tool == SWORD && game->minute >= NIGHT && can_fight) {
        bool defeated = monster && !--monster->hp;
        if (defeated) {
            ++game->dew;
            game->milestones |= FOUGHT;
        }
        spend_action(game, 2, 5);
        return defeated ? L"泥團散開了。撿到月露 +1。" : monster ? L"打中泥團了。留意牠蓄力的動作。" : L"劍揮過一陣晚風。";
    }
    return L"這裡用不上這件工具。朝目標轉身，再按空白鍵。";
}

const wchar_t *game_tool(Game *game, Fishing *fishing)
{
    Point at = game_front(game);
    Tile outside = BORDER;
    Tile *tile = inside(at) ? &game->land[at.y][at.x] : &outside;
    Plot *plot = inside(at) ? &game->plots[at.y][at.x] : NULL;
    return game_tool_at(game, fishing, tile, plot, monster_at(game, at), dark_area(game->player),
                        at.x <= 9 && at.y >= 4 && at.y <= 7 ? FIELD : GRASS);
}

bool game_repair(Game *game)
{
    if (game->day < 4 || game_has(game, REPAIRED) || game->wood < 8 || game->stone < 4) return false;
    game->wood -= 8;
    game->stone -= 4;
    game->land[7][11] = BRIDGE;
    game->milestones |= REPAIRED;
    game_advance(game, 30);
    return true;
}

bool game_visit(Game *game, int memory)
{
    if (game->minute < 600 || game->minute >= 1020) return false;
    if (game->last_visit != game->day) {
        ++game->visits;
        game->last_visit = game->day;
    }
    game->milestones |= VISIT;
    if (game->day >= 7 && memory >= 1 && memory <= 3) {
        game->memory = memory;
        game->milestones |= MEMORY;
    }
    return true;
}

static bool pay(Game *game, int amount)
{
    if (game->cash < amount) return false;
    game->cash -= amount;
    return true;
}

bool game_buy_seed(Game *game, int slot)
{
    if (!game_market_open(game) || slot < 0 || slot > 1) return false;
    int crop = game->seed_stock[game_market_day(game)][slot];
    if (!pay(game, crop_info[crop].price)) return false;
    ++game->seeds[crop];
    return true;
}

bool game_buy_food(Game *game, int item)
{
    if (item < 0 || item >= 9 || game->minute < 420 || game->minute >= 1380 || !pay(game, food_info[item].price)) return false;
    ++game->foods[item];
    return true;
}

bool game_buy_furniture(Game *game, int item)
{
    if (item < 0 || item >= 3 || !game_market_open(game) || game_market_day(game) != game->furniture_day - 3 ||
        (game->furniture & (1 << item)) || !pay(game, furniture_price[item])) return false;
    game->furniture |= 1 << item;
    return true;
}

bool game_buy_medicine(Game *game, int item)
{
    if (item < 0 || item >= 2 || game->minute < 540 || game->minute >= 1020 || !pay(game, item == 0 ? 55 : 48)) return false;
    ++game->medicines[item];
    return true;
}

bool game_eat(Game *game, int item)
{
    if (item < 0 || item >= 9 || !game->foods[item] || game->stamina >= 100) return false;
    --game->foods[item];
    game->stamina = bound(game->stamina + food_energy[item], 0, 100);
    return true;
}

bool game_medicate(Game *game, int item)
{
    if (item < 0 || item >= 2 || !game->medicines[item]) return false;
    int *stat = item == 0 ? &game->stamina : &game->health;
    if (*stat >= 100) return false;
    --game->medicines[item];
    *stat = bound(*stat + (item == 0 ? 70 : 55), 0, 100);
    return true;
}

int game_ship(Game *game)
{
    int total = 0;
    for (int i = 0; i < CROP_COUNT; ++i) {
        total += game->crops[i] * crop_info[i].sale;
        game->crops[i] = 0;
    }
    for (int water = 0; water < WATER_COUNT; ++water) {
        for (int i = 0; i < 3; ++i) {
            total += game->fish[water][i] * fish_value[water][i];
            game->fish[water][i] = 0;
        }
    }
    game->pending += total;
    return total;
}

void game_fish_tick(Fishing *fishing, bool reel)
{
    if (fishing->phase >= LANDED) return;
    if (--fishing->phase_ticks <= 0) {
        switch (fishing->phase) {
        case NO_BITE: fishing->phase = NIBBLE; fishing->phase_ticks = 9; break;
        case NIBBLE: fishing->phase = BITE; fishing->phase_ticks = 15; break;
        case BITE: fishing->phase = ESCAPED; return;
        case PULLING: fishing->phase = REELING; fishing->phase_ticks = 15; break;
        case REELING: fishing->phase = PULLING; fishing->phase_ticks = 9 + fishing->fish; break;
        default: return;
        }
    }
    if (fishing->phase != PULLING && fishing->phase != REELING) return;
    if (fishing->phase == PULLING) fishing->tension += reel ? 8 : -2;
    if (fishing->phase == REELING) {
        fishing->tension += reel ? 1 : -4;
        if (reel) fishing->progress += 3;
    }
    if (fishing->tension <= 0 || fishing->tension >= 100) fishing->phase = ESCAPED;
    else if (fishing->progress >= 100) fishing->phase = LANDED;
}

const wchar_t *game_fish_hook(Fishing *fishing)
{
    if (fishing->phase == BITE) {
        fishing->phase = REELING;
        fishing->phase_ticks = 15;
        return L"上鉤了！魚回頭時按住空白鍵收線。";
    }
    if (fishing->phase == NO_BITE || fishing->phase == NIBBLE) fishing->phase = ESCAPED;
    return L"時機早了一點，下次等浮標完全沉下去。";
}

const wchar_t *game_fish_finish(Game *game, Fishing *fishing)
{
    const wchar_t *caught = NULL;
    if (fishing->phase == LANDED) {
        ++game->fish[fishing->water][fishing->fish];
        game->milestones |= CAUGHT;
        caught = fish_name[fishing->water][fishing->fish];
    }
    game_advance(game, 30);
    return caught;
}

static const char save_tag[] = "NEWMN01";

bool game_write(const Game *game, FILE *file)
{
    return fwrite(save_tag, 1, sizeof save_tag, file) == sizeof save_tag &&
           fwrite(game, sizeof *game, 1, file) == 1;
}

bool game_read(Game *game, FILE *file)
{
    char tag[sizeof save_tag];
    Game saved;
    if (fread(tag, 1, sizeof tag, file) != sizeof tag || memcmp(tag, save_tag, sizeof tag) != 0 ||
        fread(&saved, sizeof saved, 1, file) != 1 || !inside(saved.player) ||
        saved.day < FIRST_DAY || saved.day > LAST_DAY || saved.tool < 0 || saved.tool >= TOOL_COUNT ||
        saved.selected_seed < 0 || saved.selected_seed >= CROP_COUNT ||
        saved.furniture_day < 3 || saved.furniture_day > 5 || saved.name[NAME_CAP - 1] ||
        saved.gender < 0 || saved.gender > 1 || saved.memory < 0 || saved.memory > 3 ||
        saved.goal < 0 || saved.goal > 3 || saved.minute < 0 || saved.minute > LAST_HOUR + 60) return false;
    for (int y = 0; y < MAP_H; ++y)
        for (int x = 0; x < MAP_W; ++x)
            if (saved.land[y][x] < GRASS || saved.land[y][x] > CARPENTER || saved.plots[y][x].crop > CROP_COUNT) return false;
    for (int i = 0; i < 3; ++i)
        for (int j = 0; j < 2; ++j)
            if (saved.seed_stock[i][j] < 0 || saved.seed_stock[i][j] >= CROP_COUNT ||
                saved.animal_stock[i][j] < 0 || saved.animal_stock[i][j] >= ANIMAL_COUNT) return false;
    *game = saved;
    return true;
}
