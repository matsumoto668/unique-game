#include "../game.h"
#include "../content/story.h"

#include <string.h>

#define EXPORT(name) __attribute__((export_name(#name)))

static Game game;
static Fishing fish;
static wchar_t name_input[NAME_CAP];
static Game save_input;
static const wchar_t *message = L"";

EXPORT(name_buffer) wchar_t *web_name(void) { return name_input; }
EXPORT(save_buffer) Game *web_save(void) { return &game; }
EXPORT(load_buffer) Game *web_load_buffer(void) { return &save_input; }
EXPORT(save_size) size_t web_save_size(void) { return sizeof game; }

EXPORT(load) int web_load(void)
{
    if (save_input.day < FIRST_DAY || save_input.day > LAST_DAY || save_input.name[NAME_CAP - 1] ||
        save_input.player.x < 1 || save_input.player.x >= MAP_W - 1 ||
        save_input.player.y < 1 || save_input.player.y >= MAP_H - 1 ||
        save_input.tool < HOE || save_input.tool >= TOOL_COUNT || save_input.selected_seed < 0 ||
        save_input.selected_seed >= CROP_COUNT || save_input.furniture_day < 3 || save_input.furniture_day > 5 ||
        save_input.memory < 0 || save_input.memory > 3 || save_input.goal < 0 || save_input.goal > 3) return 0;
    for (int y = 0; y < MAP_H; ++y) for (int x = 0; x < MAP_W; ++x) {
        if (save_input.land[y][x] > CARPENTER || save_input.plots[y][x].crop > CROP_COUNT) return 0;
    }
    for (int day = 0; day < 3; ++day) for (int i = 0; i < 2; ++i) {
        if (save_input.seed_stock[day][i] < 0 || save_input.seed_stock[day][i] >= CROP_COUNT ||
            save_input.animal_stock[day][i] < 0 || save_input.animal_stock[day][i] >= ANIMAL_COUNT) return 0;
    }
    game = save_input;
    message = L"已讀取存檔。";
    return 1;
}

EXPORT(start) void web_start(int gender, int gentle, uint32_t seed)
{
    name_input[NAME_CAP - 1] = 0;
    game_new(&game, name_input, gender, gentle != 0, seed);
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
    case 5: return game.player.x;
    case 6: return game.player.y;
    case 7: return game_front(&game).x;
    case 8: return game_front(&game).y;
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
    default: return 0;
    }
}

EXPORT(cell) int web_cell(int x, int y)
{
    Tile tile = game_tile(&game, (Point){x,y});
    if (tile != TILLED) return tile;
    const Plot *plot = &game.plots[y][x];
    unsigned ripe = plot->crop && plot->growth >= crop_info[plot->crop - 1].nights;
    return tile | (plot->crop << 5) | ((plot->watered || game_raining(&game)) << 8) | (ripe << 9);
}

EXPORT(monster) int web_monster(int index)
{
    const Monster *mob = &game.monsters[index];
    if (game.minute < NIGHT || !mob->hp) return 0;
    return mob->at.x | (mob->at.y << 5) | (mob->warning << 10);
}

EXPORT(move) void web_move(int dx, int dy) { game_move(&game, dx, dy); }
EXPORT(turn) void web_turn(int dx, int dy) { game.direction = (Point){dx, dy}; }
EXPORT(tool) void web_tool(int tool) { if (tool >= HOE && tool < TOOL_COUNT) game.tool = tool; }
EXPORT(seed) void web_seed(void) { game.selected_seed = (game.selected_seed + 1) % CROP_COUNT; game.tool = PLANT; }
EXPORT(wait) void web_wait(void) { game_advance(&game, 60 - game.minute % 60); message = L"等到了下一個整點。"; }
EXPORT(dodge) void web_dodge(void) { message = game_dodge(&game); }
EXPORT(sleep) void web_sleep(void) { game_sleep(&game, false); message = L"日記翻到新的一頁。"; }

EXPORT(use) int web_use(void)
{
    fish.phase = ESCAPED;
    message = game_tool(&game, &fish);
    return fish.phase == NO_BITE;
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
    case 6: return game_ship(&game);
    case 7:
        ok = game_repair(&game);
        message = ok ? L"木橋修好了。夜晚可以穿過木橋探索林地。" : L"週四起，帶 8 木材和 4 石料找明珠。";
        return ok;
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
    const wchar_t *caught = game_fish_finish(&game, &fish);
    message = caught ? L"漁獲已放進背包。" : L"收竿了。可以再試一次。";
    return caught;
}
