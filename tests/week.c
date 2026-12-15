#include "game.h"

#undef NDEBUG
#include <assert.h>
#include <stdio.h>

static void face(Game *game, int x, int y, int dx, int dy)
{
    game->player = (Point){x - dx, y - dy};
    game->direction = (Point){dx, dy};
}

static void use_tool(Game *game, Tool tool)
{
    Fishing unused;
    game->tool = tool;
    game_tool(game, &unused);
}

static void market_coverage(void)
{
    for (uint32_t seed = 1; seed <= 40; ++seed) {
        Game game;
        game_new(&game, L"", 1, true, seed);
        assert(wcscmp(game.name, L"小安") == 0);
        int seed_types = 0, animal_types = 0;
        for (int i = 0; i < 3; ++i) {
            assert(game.seed_stock[i][0] != game.seed_stock[i][1]);
            assert(game.animal_stock[i][0] != game.animal_stock[i][1]);
            for (int j = 0; j < 2; ++j) {
                seed_types |= 1 << game.seed_stock[i][j];
                animal_types |= 1 << game.animal_stock[i][j];
            }
        }
        assert(seed_types == 15 && animal_types == 15);
        assert(game.furniture_day >= 3 && game.furniture_day <= 5);
    }
}

static void visit_and_plant(Game *game)
{
    assert(game->day == FIRST_DAY && game->cash == 120);
    assert(game_tile(game, game_front(game)) == REST_HOUSE);
    assert(game_visit(game, 0));
    assert(game_visit(game, 0));
    assert(game->visits == 1 && game_has(game, VISIT));
    for (int i = 0; i < 12; ++i) assert(game_move(game, -1, 0));
    for (int i = 0; i < 6; ++i) assert(game_move(game, 0, -1));
    game->direction = (Point){0, 1};
    assert(game_tile(game, game_front(game)) == TILLED);
    use_tool(game, PLANT);
    assert(game_has(game, PLANTED) && game->seeds[0] == 5);
    use_tool(game, WATER);
    assert(game->plots[4][3].watered && game->can_water == 11);
    game_sleep(game, false);
    assert(game->day == 3 && game->minute == 360 && game->plots[4][3].growth == 1);
}

static void prepare_market(Game *game)
{
    assert(!game_buy_seed(game, 0));
    game_advance(game, 180);
    assert(game_market_open(game));
    int seed = game->seed_stock[0][0];
    int count = game->seeds[seed];
    assert(game_buy_seed(game, 0));
    assert(game->seeds[seed] == count + 1 && game->cash == 120 - crop_info[seed].price);
    for (int day = 3; day <= 5; ++day) {
        game->day = day;
        assert(game_buy_furniture(game, 1) == (day == game->furniture_day));
    }
    assert(game->furniture == 2);
    game->day = 3;
    game->minute = 960;
    assert(!game_market_open(game) && !game_buy_seed(game, 0));
    face(game, 3, 4, 0, 1);
    use_tool(game, WATER);
    game_sleep(game, false);
}

static void bridge_and_monster(Game *game)
{
    assert(game->day == 4);
    face(game, 11, 7, 1, 0);
    assert(!game_move(game, 1, 0));
    assert(!game_repair(game));
    const Point trees[] = {{7, 2}, {9, 2}};
    for (int i = 0; i < 2; ++i) { face(game, trees[i].x, trees[i].y, 0, -1); use_tool(game, AXE); }
    const Point rocks[] = {{8, 4}, {8, 6}};
    for (int i = 0; i < 2; ++i) { face(game, rocks[i].x, rocks[i].y, 1, 0); use_tool(game, PICK); }
    assert(game->wood == 8 && game->stone == 4);
    assert(game_repair(game));
    assert(game->land[7][11] == BRIDGE && !game_repair(game));
    face(game, 3, 4, 0, 1);
    use_tool(game, WATER);
    game_advance(game, NIGHT - game->minute);
    face(game, 11, 7, 1, 0);
    assert(game_move(game, 1, 0) && game_move(game, 1, 0));
    assert(game->monsters[0].at.x == 13 && game->monsters[0].at.y == 7);
    use_tool(game, SWORD);
    assert(game->monsters[0].warning);
    use_tool(game, SWORD);
    assert(game_has(game, FOUGHT) && game->dew == 1 && game->health == 100);
    game_sleep(game, false);
}

static void catch_one(Game *game)
{
    face(game, 23, 12, 1, 0);
    assert(game_tile(game, game_front(game)) == RIVER);
    game->tool = ROD;
    Fishing fish;
    game_tool(game, &fish);
    for (int tick = 0; tick < 50 && fish.phase != BITE; ++tick) game_fish_tick(&fish, false);
    assert(fish.phase == BITE);
    game_fish_hook(&fish);
    for (int tick = 0; tick < 150 && fish.phase < LANDED; ++tick)
        game_fish_tick(&fish, fish.phase == REELING);
    assert(fish.phase == LANDED);
    assert(game_fish_finish(game, &fish) && game_has(game, CAUGHT));

    game_tool(game, &fish);
    game_fish_hook(&fish);
    assert(fish.phase == ESCAPED && !game_fish_finish(game, &fish));
}

static void verify_save(const Game *game)
{
    const char *path = "build/test-week.save";
    FILE *save = fopen(path, "w+b");
    assert(save);
    assert(game_write(game, save));
    rewind(save);
    Game copy;
    assert(game_read(&copy, save));
    assert(game->day == copy.day && game->cash == copy.cash && game->milestones == copy.milestones);
    assert(copy.furniture == game->furniture && copy.finished == game->finished);
    assert(wcscmp(copy.name, game->name) == 0);
    fclose(save);
    assert(remove(path) == 0);
}

int main(void)
{
    market_coverage();
    Game game;
    game_new(&game, L"小安", 0, false, 8129u);
    visit_and_plant(&game);
    prepare_market(&game);
    bridge_and_monster(&game);
    assert(game.day == 5 && game_raining(&game));
    assert(game.plots[4][3].growth == 3 && !game.plots[4][3].watered);
    game_advance(&game, 90);
    assert(game_buy_food(&game, 0));
    game.stamina = 40;
    assert(game_eat(&game, 0) && game.stamina == 75);
    game_sleep(&game, false);
    assert(game.day == 6 && game.plots[4][3].growth == 4);
    use_tool(&game, HOE);
    assert(game.crops[0] == 1 && game_has(&game, HARVESTED));
    catch_one(&game);
    int income = game_ship(&game);
    int cash = game.cash;
    assert(income > crop_info[0].sale && game.cash == cash);
    game_sleep(&game, false);
    assert(game.day == 7 && game.last_income == income && game.cash == cash + income);
    game_advance(&game, 240);
    assert(game_visit(&game, 3) && game_has(&game, MEMORY));
    game_sleep(&game, false);
    assert(game.day == LAST_DAY);
    verify_save(&game);
    game_sleep(&game, false);
    assert(game.finished);
    verify_save(&game);
    puts("PASS: arrival, visits, crops, rain, market, bridge, night, fishing, shipping, saves and first-week ending");
    return 0;
}
