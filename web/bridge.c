#include "../game.h"
#include "../content/story.h"
#include "world.h"

#include <string.h>

#define EXPORT(name) __attribute__((export_name(#name)))

static Game game;
static Fishing fish;
static wchar_t name_input[NAME_CAP];
static Game save_input;
static const wchar_t *message = L"";
static Year year, year_input;

static bool expanded(void) { return game_has(&game, EXPANDED); }

EXPORT(name_buffer) wchar_t *web_name(void) { return name_input; }
EXPORT(save_buffer) Game *web_save(void) { return &game; }
EXPORT(load_buffer) Game *web_load_buffer(void) { return &save_input; }
EXPORT(save_size) size_t web_save_size(void) { return sizeof game; }

static bool valid_game(const Game *saved, bool year_mode)
{
    if (saved->day < FIRST_DAY || saved->day > (year_mode ? 112 * 100 : LAST_DAY) || saved->name[NAME_CAP - 1] ||
        saved->player.x < 1 || saved->player.x >= MAP_W - 1 || saved->player.y < 1 || saved->player.y >= MAP_H - 1 ||
        saved->tool < HOE || saved->tool >= TOOL_COUNT || saved->selected_seed < 0 || saved->selected_seed >= CROP_COUNT ||
        saved->furniture_day < 3 || saved->furniture_day > 5 || saved->gender < 0 || saved->gender > 1 ||
        saved->memory < 0 || saved->memory > 3 || saved->goal < 0 || saved->goal > 3 || year_mode != game_has(saved, EXPANDED)) return false;
    for (int y = 0; y < MAP_H; ++y) for (int x = 0; x < MAP_W; ++x) {
        if (saved->land[y][x] > CARPENTER || saved->plots[y][x].crop > CROP_COUNT) return false;
    }
    for (int day = 0; day < 3; ++day) for (int i = 0; i < 2; ++i) {
        if (saved->seed_stock[day][i] < 0 || saved->seed_stock[day][i] >= CROP_COUNT ||
            saved->animal_stock[day][i] < 0 || saved->animal_stock[day][i] >= ANIMAL_COUNT) return false;
    }
    return true;
}

EXPORT(load) int web_load(void)
{
    if (!valid_game(&save_input, false)) return 0;
    game = save_input;
    memset(&year, 0, sizeof year);
    message = L"已讀取存檔。";
    return 1;
}

EXPORT(year_size) size_t web_year_size(void) { return sizeof year; }
EXPORT(year_save) Year *web_year_save(void) { return &year; }
EXPORT(year_load_buffer) Year *web_year_load_buffer(void) { return &year_input; }
EXPORT(year_load) int web_year_load(void)
{
    if (!valid_game(&save_input, true) || !year_valid(&year_input, &save_input)) return 0;
    game = save_input;
    year = year_input;
    message = L"已讀取存檔。鎮上的路和田裡的作物都保留了。";
    return 1;
}

EXPORT(year_begin) int web_year_begin(void)
{
    if (!game.finished || expanded()) return 0;
    year_begin(&year, &game);
    message = L"日記翻到第二週，屋外是完整的新月鎮。按 M 看鎮圖，在門口或地圖出口按 E。";
    return 1;
}

EXPORT(start) void web_start(int gender, int gentle, uint32_t seed)
{
    name_input[NAME_CAP - 1] = 0;
    game_new(&game, name_input, gender, gentle != 0, seed);
    memset(&year, 0, sizeof year);
    message = L"面前是阿嫲的休養小屋。按 E 探望她，或沿路往西，再往北回農舍。";
}

EXPORT(stat) int web_stat(int key)
{
    switch (key) {
    case 0: return game.day;
    case 1: return game.minute;
    case 2: return game.cash;
    case 3: return game.stamina;
    case 4: return game.health;
    case 5: return expanded() ? year.at.x : game.player.x;
    case 6: return expanded() ? year.at.y : game.player.y;
    case 7: return expanded() ? year_front(&year).x : game_front(&game).x;
    case 8: return expanded() ? year_front(&year).y : game_front(&game).y;
    case 9: return game.tool;
    case 10: return game.selected_seed;
    case 11: return game.milestones;
    case 12: return game.furniture_day;
    case 13: return game.visits;
    case 14: return game.wood;
    case 15: return game.stone;
    case 16: return game.can_water;
    case 17: return game.dew;
    case 18: return game.finished;
    case 19: return game_raining(&game);
    case 20: return game_market_open(&game);
    case 21: return game.last_income;
    case 22: return game.furniture;
    case 23: return game.gender;
    case 24: return game.pending;
    case 25: return game.fibre;
    case 26: return expanded();
    case 27: return expanded() ? year.area : WORLD_MAPS - 1;
    case 28: return ((game.day - 1) / 28) % 4;
    case 29: return (game.day - 1) % 28 + 1;
    case 30: return (game.day - 1) / 112 + 1;
    case 31: return expanded() ? year.samples : 0;
    case 32: return expanded() ? year.project : 0;
    case 33: return expanded() ? year.upgrade : 0;
    default: return 0;
    }
}

EXPORT(label) const wchar_t *web_label(int id, int index)
{
    switch (id) {
    case 0: return message;
    case 1: return game.name;
    case 2: return tool_name[index];
    case 3: return crop_info[index].name;
    case 4: return animal_info[index].name;
    case 5: return food_info[index].name;
    case 6: return furniture_name[index];
    case 7: return intro_scene[index].location;
    case 8: return intro_scene[index].heading;
    case 9: return intro_scene[index].text;
    case 10: return memory_text[game.memory];
    case 11: return goal_text[game.goal];
    default: return L"";
    }
}

EXPORT(items) int web_items(int id, int index)
{
    int slot = game_market_day(&game);
    switch (id) {
    case 0: return game.seeds[index];
    case 1: return game.foods[index];
    case 2: return game.medicines[index];
    case 3: return game.crops[index];
    case 4: return slot >= 0 ? game.seed_stock[slot][index] : -1;
    case 5: return slot >= 0 ? game.animal_stock[slot][index] : -1;
    case 6: return crop_info[index].price;
    case 7: return crop_info[index].nights;
    case 8: return animal_info[index].price;
    case 9: return food_info[index].price;
    case 10: return food_energy[index];
    case 11: return furniture_price[index];
    case 12: return expanded() ? year.animals[index] : 0;
    case 13: return expanded() ? year.goods[index] : 0;
    case 14: return game.fish[index / 3][index % 3];
    default: return 0;
    }
}

EXPORT(cell) int web_cell(int x, int y)
{
    if (expanded()) return year_cell(&year, &game, (Point){x,y});
    Tile tile = game_tile(&game, (Point){x,y});
    if (tile != TILLED) return tile;
    const Plot *plot = &game.plots[y][x];
    unsigned ripe = plot->crop && plot->growth >= crop_info[plot->crop - 1].nights;
    return tile | (plot->crop << 5) | ((plot->watered || game_raining(&game)) << 8) | (ripe << 9) | (plot->growth << 11);
}

EXPORT(monster) int web_monster(int index)
{
    const Monster *mob = expanded() ? &year.monsters[index] : &game.monsters[index];
    if (game.minute < NIGHT || !mob->hp) return 0;
    return mob->at.x | (mob->at.y << 5) | (mob->warning << 10) | ((expanded() ? year.creature[index] : 1) << 11);
}

EXPORT(move) void web_move(int dx, int dy)
{
    if (!expanded()) { game_move(&game, dx, dy); return; }
    int prior = game.day, area = year.area;
    bool moved = year_move(&year, &game, dx, dy, false);
    if (year.area != area) message = L"循著路牌，到了新地方。";
    year_end_turn(&year, &game, prior, moved);
}
EXPORT(turn) void web_turn(int dx, int dy)
{
    if (expanded()) year.direction = (Point){dx,dy};
    else game.direction = (Point){dx, dy};
}
EXPORT(tool) void web_tool(int tool) { if (tool >= HOE && tool < TOOL_COUNT) game.tool = tool; }
EXPORT(seed) void web_seed(void) { game.selected_seed = (game.selected_seed + 1) % CROP_COUNT; game.tool = PLANT; }
EXPORT(wait) void web_wait(void)
{
    int prior = game.day;
    game_advance(&game, 60 - game.minute % 60);
    if (expanded()) year_end_turn(&year, &game, prior, true);
    message = L"等到了下一個整點。";
}
EXPORT(dodge) void web_dodge(void)
{
    if (!expanded()) { message = game_dodge(&game); return; }
    int prior = game.day;
    bool moved = year_move(&year, &game, -year.direction.x, -year.direction.y, true);
    message = moved ? L"往後閃了一步。" : L"後方沒有可閃的位置，或體力不足。";
    year_end_turn(&year, &game, prior, moved);
}
EXPORT(sleep) void web_sleep(void)
{
    int prior = game.day;
    game_sleep(&game, false);
    if (expanded()) year_end_turn(&year, &game, prior, false);
    message = L"日記翻到新的一頁。";
}

EXPORT(use) int web_use(void)
{
    fish.phase = ESCAPED;
    message = expanded() ? year_tool(&year, &game, &fish) : game_tool(&game, &fish);
    return fish.phase == NO_BITE;
}

EXPORT(world_condition) int web_world_condition(int condition) { return year_condition(&year, &game, condition); }
EXPORT(world_removed) int web_world_removed(int x, int y) { return expanded() && year_removed(&year, (Point){x,y}); }
EXPORT(world_hint) int web_world_hint(int near) { return expanded() ? year_hint(&year, &game, near != 0) : 0; }
EXPORT(world_enter) int web_world_enter(int index)
{
    if (!expanded()) return 0;
    int result = year_enter(&year, &game, index);
    if (result == 1) message = L"到了新的地方。";
    return result;
}

EXPORT(world_guest) void web_world_guest(int guest)
{
    if (expanded()) year_guest(&year, &game, guest);
}

EXPORT(world_event) int web_world_event(int index)
{
    if (!expanded()) return 0;
    int prior = game.day;
    fish.phase = ESCAPED;
    message = year_event(&year, &game, index, &fish);
    year_end_turn(&year, &game, prior, false);
    return fish.phase == NO_BITE;
}

EXPORT(world_choice) void web_world_choice(int kind, int index)
{
    if (expanded()) message = year_choice(&year, &game, kind, index);
}

/* Shared panels preserve the same hour checks and first-week rewards on larger maps. */
EXPORT(world_panel) int web_world_panel(int tile)
{
    if (!expanded()) return 0;
    if (tile == REST_HOUSE) {
        if (!game_visit(&game, 0)) { message = L"探望時間是 10:00–17:00，請稍後再來。"; return 0; }
        year_guest(&year, &game, 0);
    }
    if (tile == CLINIC) {
        if (game.minute < 540 || game.minute >= 1020) { message = L"診所營業時間 09:00–17:00。"; return 0; }
        year_guest(&year, &game, 0);
    }
    if (tile == SEED_STALL || tile == ANIMAL_STALL || tile == FURNITURE_STALL) {
        if (!game_market_open(&game)) { message = L"市集週三至週五 09:00–16:00。"; return 0; }
        if (tile == FURNITURE_STALL && game_market_day(&game) != game.furniture_day - 3) { message = L"到公告欄查看家具攤的開市日。"; return 0; }
        if (tile == SEED_STALL) year_guest(&year, &game, 3);
    }
    if (tile == STORE) {
        if (game.minute < 420 || game.minute >= 1380) { message = L"67 營業時間是 07:00–23:00。"; return 0; }
        if (game_has(&game, MARKET) && !game_has(&game, DELIVERED)) { ++game.foods[0]; game.milestones |= DELIVERED; message = L"小滿收到種子，也送你一份便當。"; }
        year_guest(&year, &game, 4);
    }
    return tile;
}

EXPORT(interact) int web_interact(void)
{
    Tile tile = game_tile(&game, game_front(&game));
    if (game_tile(&game, game.player) == DOOR && tile != BOX) return DOOR;
    if (tile == BROKEN) return CARPENTER;
    if (tile == REST_HOUSE && !game_visit(&game, 0)) {
        message = L"阿嫲在休息。探望時間是 10:00–17:00。";
        return 0;
    }
    if ((tile == SEED_STALL || tile == ANIMAL_STALL || tile == FURNITURE_STALL) && !game_market_open(&game)) {
        message = L"市集週三至週五 09:00–16:00。";
        return 0;
    }
    if (tile == FURNITURE_STALL && game.day != game.furniture_day) {
        message = L"家具攤的開市日貼在廣場公告欄。";
        return 0;
    }
    if (tile == SEED_STALL && !game_has(&game, MARKET)) {
        game.seeds[CARROT] += 2;
        game.milestones |= MARKET;
        message = L"春枝送了你兩顆胡蘿蔔種子。";
    }
    if (tile == STORE) {
        if (game.minute < 420 || game.minute >= 1380) { message = L"67 營業時間 07:00–23:00。"; return 0; }
        if (game.day >= 5 && game_has(&game, MARKET) && !game_has(&game, DELIVERED)) {
            ++game.foods[0];
            game.milestones |= DELIVERED;
            message = L"春枝的種子送到了。小滿送你一份照燒雞便當。";
        }
    }
    if (tile == CLINIC && (game.minute < 540 || game.minute >= 1020)) { message = L"診所營業時間 09:00–17:00。"; return 0; }
    if (tile < DOOR) message = L"轉向門口、人物或攤位，再按 E 互動。";
    return tile >= DOOR ? tile : 0;
}

EXPORT(action) int web_action(int kind, int item)
{
    bool ok = false;
    switch (kind) {
    case 0: ok = game_buy_seed(&game, item); break;
    case 1: ok = game_buy_furniture(&game, item); break;
    case 2: ok = game_buy_food(&game, item); break;
    case 3: ok = game_eat(&game, item); break;
    case 4: ok = game_buy_medicine(&game, item); break;
    case 5: ok = game_medicate(&game, item); break;
    case 6: {
        int extra = 0;
        if (expanded()) {
            static const int prices[] = {24,50,70,140};
            for (int i = 0; i < ANIMAL_COUNT; ++i) { extra += year.goods[i] * prices[i]; year.goods[i] = 0; }
            game.pending += extra;
        }
        return game_ship(&game) + extra;
    }
    case 7: {
        int prior = game.day;
        ok = game_repair(&game);
        if (expanded()) year_end_turn(&year, &game, prior, false);
        message = ok ? L"木橋修好了。夜晚可以穿過木橋探索林地。" : L"週四起，帶 8 木材和 4 石料找明珠。";
        return ok;
    }
    case 8:
        ok = game_visit(&game, item);
        message = item == 1 ? L"阿嫲問你在城裡都跟誰吃晚餐。" : item == 2 ? L"阿嫲說，第一次收成記得留一把。" : L"阿嫲挪了挪椅子，你們一起聽窗外的水聲。";
        return ok;
    case 9:
        if (game.day == LAST_DAY && item >= 1 && item <= 3) {
            game.goal = item;
            game.milestones |= GOAL;
            message = L"下週想做的事已寫進日記。";
            return 1;
        }
        return 0;
    default: return 0;
    }
    message = ok ? L"已拿到背包裡或補充狀態。" : L"目前無法進行。請查看錢包、時間或體力。";
    return ok;
}

EXPORT(fish_hook) void web_fish_hook(void) { message = game_fish_hook(&fish); }
EXPORT(fish_tick) void web_fish_tick(int reel) { game_fish_tick(&fish, reel != 0); }
EXPORT(fish_stat) int web_fish_stat(int key) { return key == 0 ? fish.phase : key == 1 ? fish.tension : fish.progress; }
EXPORT(fish_finish) const wchar_t *web_fish_finish(void)
{
    int prior = game.day;
    const wchar_t *caught = game_fish_finish(&game, &fish);
    if (expanded()) year_end_turn(&year, &game, prior, true);
    message = caught ? L"漁獲已放進背包。" : L"收竿了。可以再試一次。";
    return caught;
}
