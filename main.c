#include "app.h"
#include "content/story.h"

#include <stdarg.h>
#include <stdlib.h>
#include <string.h>
#include <imm.h>
#include <windowsx.h>

static App app;

static void text_format(wchar_t *out, size_t count, const wchar_t *format, ...)
{
    va_list args;
    va_start(args, format);
    vswprintf(out, count, format, args);
    va_end(args);
    out[count - 1] = 0;
}

static void say(const wchar_t *text)
{
    text_format(app.status, _countof(app.status), L"%ls", text);
}

static void heading(Menu *menu, const wchar_t *label, const wchar_t *title, const wchar_t *story)
{
    menu->label = label;
    text_format(menu->heading, _countof(menu->heading), L"%ls", title);
    text_format(menu->story, _countof(menu->story), L"%ls", story);
}

static void option(Menu *menu, const wchar_t *format, ...)
{
    if (menu->count >= (int)_countof(menu->options)) return;
    wchar_t *line = menu->options[menu->count++];
    va_list args;
    va_start(args, format);
    vswprintf(line, _countof(menu->options[0]), format, args);
    va_end(args);
    line[_countof(menu->options[0]) - 1] = 0;
}

void app_menu(const App *state, Menu *menu)
{
    const Game *game = &state->game;
    *menu = (Menu){0};
    switch (state->panel) {
    case HOME_PANEL:
        heading(menu, L"農舍", L"回家了", L"木床、衣櫃和阿嫲留下的餐桌。窗外聽得見溪水，床邊的日記等著你寫下一頁。");
        option(menu, L"睡到隔天　存檔並恢復體力");
        option(menu, L"翻開日記");
        break;
    case GRANDMA:
        heading(menu, L"休養小屋・10:00–17:00", L"阿嫲", game->visits == 1 ?
                L"乖孫，吃過了沒？桌上是小麥。小時候你才澆兩瓢水，就跑去溪裡抓蝦。今天想從哪一件事講起？" :
                L"阿嫲慢慢把茶杯挪給你。「你來就好。我今天一直在想，你有沒有找到溪邊那條小路。」");
        option(menu, L"說起在城裡工作的日子");
        option(menu, L"聊聊這幾天的農場");
        option(menu, L"坐在窗邊陪阿嫲");
        break;
    case SEEDS_PANEL: {
        heading(menu, L"市集・種子攤", L"許春枝", L"種子按包算，每包能種一格。下過雨的土很容易翻，記得看看日記上的天氣。");
        int day = game_market_day(game);
        if (day >= 0) for (int i = 0; i < 2; ++i) {
            const CropInfo *crop = &crop_info[game->seed_stock[day][i]];
            option(menu, L"%ls　%d 元／%d 晚熟成", crop->name, crop->price, crop->nights);
        }
        break;
    }
    case ANIMALS_PANEL: {
        heading(menu, L"市集・動物攤", L"巡迴牧場", L"今天來了兩種動物。先把名字記在日記，等農場有合適的屋舍，就能帶牠們回家。");
        int day = game_market_day(game);
        if (day >= 0) for (int i = 0; i < 2; ++i) {
            const ShopItem *animal = &animal_info[game->animal_stock[day][i]];
            option(menu, L"詢問 %ls　%d 元", animal->name, animal->price);
        }
        break;
    }
    case FURNITURE_PANEL:
        heading(menu, L"市集・家具攤", L"今天的家具", L"新添的家具會送到農舍裡。家具攤每週開一天，開市日貼在公告欄。");
        for (int i = 0; i < 3; ++i)
            option(menu, L"%ls　%ls%d 元", furniture_name[i], game->furniture & (1 << i) ? L"已買／原價 " : L"", furniture_price[i]);
        break;
    case SHOP:
        heading(menu, L"six-seven 便利店", L"鄭小滿", L"便當和飲料會放進背包。想補體力時按 B 打開背包就能吃。錢包與補給會一起存檔。");
        for (int i = 0; i < 9; ++i) option(menu, L"%ls　%d 元／+%d", food_info[i].name, food_info[i].price, food_energy[i]);
        break;
    case CLINIC_PANEL:
        heading(menu, L"慧真診所", L"林惠真", L"阿嫲就在隔壁休養。你常走溪邊那條路嗎？帶個補給，晚上回來也有得用。");
        option(menu, L"體力藥　55 元／體力 +70");
        option(menu, L"生命藥　48 元／生命 +55");
        break;
    case NOTICE_PANEL:
        heading(menu, L"中央廣場", L"市集公告欄", L"");
        text_format(menu->story, _countof(menu->story),
                    L"市集開放　週三、週四、週五 09:00–16:00\n家具攤　這週%ls開市\n阿嫲探望時間　每天 10:00–17:00\n天氣　週五下雨，露天作物會自動澆水。週四可以找橋頭的明珠修木橋。",
                    weekday[game->furniture_day - 1]);
        break;
    case BRIDGE_PANEL:
        heading(menu, L"農場橋頭", L"吳明珠", game_has(game, REPAIRED) ?
                L"新木板還有一點樹香。溪對岸那段路晚上會有泥團，舊劍帶著，門廊那盞燈會等你回來。" :
                L"橋底卡著落枝。我週四起可以過來。你先砍兩棵樹、敲兩塊石頭，湊齊 8 木材和 4 石料就能修。" );
        if (!game_has(game, REPAIRED)) option(menu, L"修橋　木材 %d／8　石料 %d／4", game->wood, game->stone);
        break;
    case DIARY:
        heading(menu, L"新月鎮日記", L"這一週都過了些什麼", L"");
        text_format(menu->story, _countof(menu->story),
                    L"春季第 %d 天・%ls　錢包 %d 元\n探望阿嫲 %d 天　收成%ls　釣魚%ls　修橋%ls\n%ls\n%ls",
                    game->day, weekday[(game->day - 1) % 7], game->cash, game->visits,
                    game_has(game, HARVESTED) ? L"已記錄" : L"等熟成", game_has(game, CAUGHT) ? L"已記錄" : L"等上鉤",
                    game_has(game, REPAIRED) ? L"已完成" : L"待修", memory_text[game->memory], goal_text[game->goal]);
        if (game->day == LAST_DAY) for (int i = 1; i <= 3; ++i) option(menu, L"%ls", goal_text[i]);
        break;
    case BAG:
        heading(menu, L"隨身背包", L"種子、收成與補給", L"");
        text_format(menu->story, _countof(menu->story),
                    L"木材 %d　石料 %d　纖維 %d　月露 %d　水壺 %d／12\n種子　小麥 %d　高麗菜 %d　胡蘿蔔 %d　草莓 %d\n收成　小麥 %d　高麗菜 %d　胡蘿蔔 %d　草莓 %d",
                    game->wood, game->stone, game->fibre, game->dew, game->can_water,
                    game->seeds[0], game->seeds[1], game->seeds[2], game->seeds[3],
                    game->crops[0], game->crops[1], game->crops[2], game->crops[3]);
        for (int i = 0; i < 9; ++i) if (game->foods[i]) option(menu, L"吃 %ls ×%d　+%d 體力", food_info[i].name, game->foods[i], food_energy[i]);
        if (game->medicines[0]) option(menu, L"使用體力藥 ×%d", game->medicines[0]);
        if (game->medicines[1]) option(menu, L"使用生命藥 ×%d", game->medicines[1]);
        break;
    case SHIPPING:
        heading(menu, L"農舍旁", L"出貨箱", L"把背包裡的農產和魚一次出貨。鎮上會在隔天清晨結帳。想留一份收成，就先放在背包裡。");
        option(menu, L"出貨所有農產和魚");
        break;
    case FISHER_PANEL:
        heading(menu, L"鎮河橋下", L"蔡海生", L"浮標抖一抖先等，沉下去才提竿。魚往外衝的時候放鬆線，等牠回頭，你再收。去溪邊、河邊或海邊，選 7 拋竿。");
        break;
    default: break;
    }
}

RECT app_option_rect(int index, int count)
{
    int columns = count > 5 ? 2 : 1;
    int column = index % columns;
    int row = index / columns;
    int x = 300 + column * 292;
    int y = 390 + row * 37;
    return (RECT){x, y, x + (columns == 2 ? 283 : 575), y + 32};
}

static void panel(Panel value)
{
    app.panel = value;
    app.focus = 0;
}

static bool save_game(void)
{
    wchar_t temp[MAX_PATH];
    text_format(temp, _countof(temp), L"%ls.tmp", app.save);
    FILE *file = _wfopen(temp, L"wb");
    if (!file) return false;
    bool ok = game_write(&app.game, file);
    if (fclose(file) != 0) ok = false;
    if (ok) ok = MoveFileExW(temp, app.save, MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH) != 0;
    if (!ok) DeleteFileW(temp);
    else app.save_found = true;
    return ok;
}

static bool load_game(void)
{
    FILE *file = _wfopen(app.save, L"rb");
    if (!file) return false;
    bool ok = game_read(&app.game, file);
    fclose(file);
    return ok;
}

static void finish_turn(int day_before)
{
    if (app.game.day == day_before && !app.game.finished) return;
    panel(CLOSED);
    app.fishing_open = app.reel = false;
    if (app.game.finished) app.stage = RECAP;
    if (!save_game()) {
        say(L"遊戲進度仍在，但存檔寫入失敗。請確認程式所在資料夾可寫入。" );
    } else if (app.game.last_income) {
        text_format(app.status, _countof(app.status), L"早安。昨晚的出貨已收款 %d 元，進度已儲存。", app.game.last_income);
    } else {
        say(L"日記翻到新的一天。進度已儲存。" );
    }
}

static void visit(void)
{
    if (game_visit(&app.game, 0)) panel(GRANDMA);
    else say(L"阿嫲這會兒在休息。探望時間是 10:00–17:00。" );
}

static void interact(void)
{
    Game *game = &app.game;
    Tile tile = game_tile(game, game_front(game));
    if (game_tile(game, game->player) == DOOR && tile != BOX) tile = DOOR;
    switch (tile) {
    case DOOR: panel(HOME_PANEL); break;
    case BOX: panel(SHIPPING); break;
    case NOTICE: panel(NOTICE_PANEL); break;
    case REST_HOUSE: visit(); break;
    case CARPENTER: case BROKEN: panel(BRIDGE_PANEL); break;
    case FISHER: panel(FISHER_PANEL); break;
    case CLINIC:
        if (game->minute >= 540 && game->minute < 1020) panel(CLINIC_PANEL);
        else say(L"診所營業時間 09:00–17:00。" );
        break;
    case STORE:
        if (game->minute < 420 || game->minute >= 1380) say(L"67 營業時間 07:00–23:00。" );
        else {
            if (game->day >= 5 && game_has(game, MARKET) && !game_has(game, DELIVERED)) {
                ++game->foods[0];
                game->milestones |= DELIVERED;
                say(L"幫春枝送到種子了。小滿請你吃一份照燒雞便當，放進背包了。" );
            }
            panel(SHOP);
        }
        break;
    case SEED_STALL: case ANIMAL_STALL: case FURNITURE_STALL:
        if (!game_market_open(game)) {
            say(L"市場週三至週五 09:00–16:00 開市。" );
        } else if (tile == FURNITURE_STALL && game->day != game->furniture_day) {
            text_format(app.status, _countof(app.status), L"家具攤這週%ls才開。", weekday[game->furniture_day - 1]);
        } else if (tile == SEED_STALL) {
            if (!game_has(game, MARKET)) {
                game->seeds[CARROT] += 2;
                game->milestones |= MARKET;
                say(L"春枝送你兩顆胡蘿蔔種子。週五可到 67 幫她送貨。" );
            }
            panel(SEEDS_PANEL);
        } else panel(tile == ANIMAL_STALL ? ANIMALS_PANEL : FURNITURE_PANEL);
        break;
    default: say(L"轉向門口、人物或攤位，再按 E 互動。" ); break;
    }
}

static void select_option(int index)
{
    Game *game = &app.game;
    Menu menu;
    app_menu(&app, &menu);
    if (index < 0 || index >= menu.count) return;
    int day_before = game->day;
    switch (app.panel) {
    case HOME_PANEL:
        if (index == 0) game_sleep(game, false);
        else panel(DIARY);
        break;
    case GRANDMA: {
        static const wchar_t *const reply[] = {
            L"阿嫲說：「你阿公以前趕車也是這樣，回家第一件事就是煮一鍋飯。」",
            L"阿嫲說：「第一次收成記得留一把，等我回去煮給你吃。」",
            L"阿嫲挪了挪椅子。兩人就這樣聽了一會兒溪水。"
        };
        game_visit(game, index + 1);
        say(reply[index]);
        panel(CLOSED);
        break;
    }
    case SEEDS_PANEL: say(game_buy_seed(game, index) ? L"買好了。種子已放進背包。" : L"錢不夠，或攤位已收市。" ); break;
    case ANIMALS_PANEL: say(L"牧場老闆把名字和售價寫給你。等屋舍蓋好就能來挑。" ); panel(CLOSED); break;
    case FURNITURE_PANEL: say(game_buy_furniture(game, index) ? L"家具已送到農舍。" : L"這件家具已買過，或錢不夠。" ); break;
    case SHOP: say(game_buy_food(game, index) ? L"補給放進背包了。" : L"現在無法購買這項商品。" ); break;
    case CLINIC_PANEL: say(game_buy_medicine(game, index) ? L"藥放進背包了。" : L"現在無法購買這項藥。" ); break;
    case BRIDGE_PANEL:
        if (game_repair(game)) { say(L"木橋修好了。穿過木橋就是溪對岸的林地。" ); panel(CLOSED); }
        else say(L"週四起，帶 8 木材和 4 石料來找明珠。" );
        break;
    case DIARY:
        game->goal = index + 1;
        game->milestones |= GOAL;
        say(L"下週想做的事已經寫進日記。" );
        panel(CLOSED);
        break;
    case BAG: {
        int option_index = 0;
        bool used = false;
        for (int i = 0; i < 9; ++i) if (game->foods[i] && option_index++ == index) { used = game_eat(game, i); break; }
        if (!used && option_index <= index) for (int i = 0; i < 2; ++i) if (game->medicines[i] && option_index++ == index) { used = game_medicate(game, i); break; }
        say(used ? L"已使用補給。" : L"現在的狀態已滿。" );
        if (used) panel(CLOSED);
        break;
    }
    case SHIPPING: {
        int income = game_ship(game);
        if (income) text_format(app.status, _countof(app.status), L"出貨完成。隔天可收 %d 元。", income);
        else say(L"背包裡目前沒有可出貨的收成。" );
        panel(CLOSED);
        break;
    }
    default: break;
    }
    finish_turn(day_before);
}

static void begin_intro(void)
{
    GetWindowTextW(app.name_field, app.player_name, NAME_CAP);
    wchar_t *name = app.player_name;
    while (*name == L' ' || *name == L'　') ++name;
    if (name != app.player_name) memmove(app.player_name, name, (wcslen(name) + 1) * sizeof *name);
    size_t n = wcslen(app.player_name);
    while (n && (app.player_name[n - 1] == L' ' || app.player_name[n - 1] == L'　')) app.player_name[--n] = 0;
    if (!app.player_name[0]) wcscpy(app.player_name, L"小安");
    app.stage = INTRO;
    app.intro = 0;
    app.frames = 0;
    ShowWindow(app.name_field, SW_HIDE);
    SetFocus(app.hwnd);
}

static void enter_world(void)
{
    game_new(&app.game, app.player_name, app.gender, app.gentle, (uint32_t)GetTickCount());
    app.stage = WORLD;
    say(L"鎮長送你到休養小屋。按 E 看阿嫲，或往左沿路走，再往北回農舍。");
}

static void intro_next(bool skip)
{
    if (skip || ++app.intro >= (int)_countof(intro_scene)) enter_world();
    app.frames = 0;
}

static void resume(void)
{
    if (!load_game()) { say(L"沒有可讀取的第一週存檔。" ); return; }
    ShowWindow(app.name_field, SW_HIDE);
    SetFocus(app.hwnd);
    panel(CLOSED);
    app.stage = app.game.finished ? RECAP : WORLD;
    say(L"已讀取存檔。" );
}

static void title_screen(void)
{
    app.stage = TITLE;
    panel(CLOSED);
    ShowWindow(app.name_field, SW_SHOW);
    SetFocus(app.hwnd);
}

static void fishing_close(void)
{
    int before = app.game.day;
    const wchar_t *caught = game_fish_finish(&app.game, &app.fishing);
    if (caught) text_format(app.status, _countof(app.status), L"釣到 %ls！放進背包了。", caught);
    else say(L"魚回到水裡了。換個位置，或再拋一次吧。" );
    app.fishing_open = app.reel = false;
    finish_turn(before);
}

static void key_down(WPARAM key, bool repeated)
{
    if (app.stage == TITLE) {
        if (key == '1' || key == '2') app.gender = (int)(key - '1');
        else if (key == 'G') app.gentle = !app.gentle;
        else if (key == VK_RETURN) begin_intro();
        else if (key == 'L' && app.save_found) resume();
        return;
    }
    if (app.stage == INTRO) {
        if (!repeated && (key == VK_SPACE || key == VK_RETURN)) intro_next(false);
        else if (key == VK_ESCAPE) intro_next(true);
        return;
    }
    if (app.stage == RECAP) {
        if (key == VK_RETURN || key == VK_ESCAPE) title_screen();
        return;
    }
    if (app.fishing_open) {
        if (key == VK_ESCAPE) { fishing_close(); return; }
        if (key == VK_SPACE && !repeated) {
            if (app.fishing.phase <= BITE) say(game_fish_hook(&app.fishing));
            else if (app.fishing.phase >= LANDED) fishing_close();
            app.reel = app.fishing_open;
        }
        return;
    }
    if (app.panel != CLOSED) {
        Menu menu;
        app_menu(&app, &menu);
        if (key == VK_ESCAPE) panel(CLOSED);
        else if (!repeated && key >= '1' && key <= '9') select_option((int)(key - '1'));
        else if (key == VK_UP && app.focus > 0) --app.focus;
        else if (key == VK_DOWN && app.focus + 1 < menu.count) ++app.focus;
        else if (!repeated && key == VK_RETURN) select_option(app.focus);
        return;
    }
    Game *game = &app.game;
    int before = game->day;
    if (key == VK_UP || key == 'W') game_move(game, 0, -1);
    if (key == VK_DOWN || key == 'S') game_move(game, 0, 1);
    if (key == VK_LEFT || key == 'A') game_move(game, -1, 0);
    if (key == VK_RIGHT || key == 'D') game_move(game, 1, 0);
    if (repeated) { finish_turn(before); return; }
    if (key >= '1' && key <= '8') game->tool = (int)(key - '1');
    if (key == 'Q') {
        game->selected_seed = (game->selected_seed + 1) % CROP_COUNT;
        game->tool = PLANT;
        text_format(app.status, _countof(app.status), L"%ls種子 ×%d", crop_info[game->selected_seed].name, game->seeds[game->selected_seed]);
    }
    if (key == VK_SPACE) {
        app.fishing.phase = ESCAPED;
        say(game_tool(game, &app.fishing));
        app.fishing_open = app.fishing.phase == NO_BITE;
        app.reel = false;
    }
    if (key == 'E') interact();
    if (key == 'B') panel(BAG);
    if (key == VK_TAB) panel(DIARY);
    if (key == 'T') {
        game_advance(game, 60 - game->minute % 60);
        say(L"等到了下一個整點。" );
    }
    if (key == VK_SHIFT) say(game_dodge(game));
    if (key == VK_ESCAPE) panel(DIARY);
    finish_turn(before);
}

static RECT canvas_area(HWND window)
{
    RECT client;
    GetClientRect(window, &client);
    int width = client.right;
    int height = client.bottom;
    if (width < 1 || height < 1) return (RECT){0, 0, 1, 1};
    if (width * CANVAS_H > height * CANVAS_W) width = height * CANVAS_W / CANVAS_H;
    else height = width * CANVAS_H / CANVAS_W;
    int left = (client.right - width) / 2;
    int top = (client.bottom - height) / 2;
    return (RECT){left, top, left + width, top + height};
}

static void size_name_field(void)
{
    RECT area = canvas_area(app.hwnd);
    int scale_x = area.right - area.left;
    int scale_y = area.bottom - area.top;
    MoveWindow(app.name_field, area.left + 780 * scale_x / CANVAS_W,
               area.top + 245 * scale_y / CANVAS_H, 310 * scale_x / CANVAS_W,
               42 * scale_y / CANVAS_H, TRUE);
}

static bool at_rect(int x, int y, int l, int t, int r, int b)
{
    return x >= l && x < r && y >= t && y < b;
}

static void click(int x, int y)
{
    if (app.stage == TITLE) {
        if (at_rect(x,y,775,333,930,378)) app.gender = 0;
        else if (at_rect(x,y,945,333,1100,378)) app.gender = 1;
        else if (at_rect(x,y,775,403,1100,449)) app.gentle = !app.gentle;
        else if (at_rect(x,y,775,493,1100,547)) begin_intro();
        else if (app.save_found && at_rect(x,y,775,565,1100,612)) resume();
        return;
    }
    if (app.stage == INTRO) { intro_next(false); return; }
    if (app.stage == RECAP) { title_screen(); return; }
    if (app.fishing_open) {
        if (app.fishing.phase >= LANDED) fishing_close();
        else if (app.fishing.phase <= BITE) say(game_fish_hook(&app.fishing));
        else app.reel = true;
        return;
    }
    if (app.panel != CLOSED) {
        Menu menu;
        app_menu(&app, &menu);
        for (int i = 0; i < menu.count; ++i) {
            RECT rect = app_option_rect(i, menu.count);
            if (at_rect(x,y,rect.left,rect.top,rect.right,rect.bottom)) { select_option(i); return; }
        }
        if (at_rect(x,y,827,156,881,203)) panel(CLOSED);
        return;
    }
    if (at_rect(x,y,32,711,864,759)) { app.game.tool = (x - 32) / 104; return; }
    if (at_rect(x,y,898,625,1012,668)) { panel(DIARY); return; }
    if (at_rect(x,y,1023,625,1147,668)) { panel(BAG); return; }
    int dx = (x - MAP_X) / TILE_SIZE - app.game.player.x;
    int dy = (y - MAP_Y) / TILE_SIZE - app.game.player.y;
    if (at_rect(x,y,MAP_X,MAP_Y,MAP_X + MAP_W*TILE_SIZE,MAP_Y + MAP_H*TILE_SIZE) && abs(dx) + abs(dy) == 1) {
        app.game.direction = (Point){dx, dy};
        Tile tile = game_tile(&app.game, game_front(&app.game));
        if (tile >= DOOR) interact();
        else key_down(VK_SPACE, false);
    }
}

static LRESULT CALLBACK edit_input(HWND window, UINT msg, WPARAM wparam, LPARAM lparam)
{
    WNDPROC original = (WNDPROC)GetPropW(window, L"oldproc");
    if (msg == WM_KEYDOWN && wparam == VK_RETURN) { begin_intro(); InvalidateRect(app.hwnd, NULL, FALSE); return 0; }
    return CallWindowProcW(original, window, msg, wparam, lparam);
}

static LRESULT CALLBACK window_proc(HWND window, UINT msg, WPARAM wparam, LPARAM lparam)
{
    switch (msg) {
    case WM_SIZE:
        if (app.name_field) size_name_field();
        InvalidateRect(window, NULL, FALSE);
        return 0;
    case WM_GETMINMAXINFO: {
        MINMAXINFO *sizes = (MINMAXINFO *)lparam;
        sizes->ptMinTrackSize = (POINT){790, 570};
        return 0;
    }
    case WM_TIMER:
        ++app.frames;
        if (app.fishing_open) game_fish_tick(&app.fishing, app.reel);
        InvalidateRect(window, NULL, FALSE);
        return 0;
    case WM_KEYDOWN: key_down(wparam, (lparam & (1L << 30)) != 0); InvalidateRect(window, NULL, FALSE); return 0;
    case WM_KEYUP: if (wparam == VK_SPACE) app.reel = false; return 0;
    case WM_KILLFOCUS: app.reel = false; return 0;
    case WM_LBUTTONDOWN: {
        RECT area = canvas_area(window);
        SetFocus(window);
        click((GET_X_LPARAM(lparam) - area.left) * CANVAS_W / (area.right - area.left),
              (GET_Y_LPARAM(lparam) - area.top) * CANVAS_H / (area.bottom - area.top));
        InvalidateRect(window, NULL, FALSE);
        return 0;
    }
    case WM_LBUTTONUP: app.reel = false; return 0;
    case WM_ERASEBKGND: return 1;
    case WM_PAINT: {
        PAINTSTRUCT paint;
        HDC dc = BeginPaint(window, &paint);
        HDC buffer = CreateCompatibleDC(dc);
        HBITMAP bitmap = CreateCompatibleBitmap(dc, CANVAS_W, CANVAS_H);
        HGDIOBJ previous = SelectObject(buffer, bitmap);
        draw_game(buffer, &app);
        RECT area = canvas_area(window);
        RECT client;
        GetClientRect(window, &client);
        FillRect(dc, &client, (HBRUSH)GetStockObject(BLACK_BRUSH));
        SetStretchBltMode(dc, HALFTONE);
        StretchBlt(dc, area.left, area.top, area.right - area.left, area.bottom - area.top,
                   buffer, 0, 0, CANVAS_W, CANVAS_H, SRCCOPY);
        SelectObject(buffer, previous);
        DeleteObject(bitmap);
        DeleteDC(buffer);
        EndPaint(window, &paint);
        return 0;
    }
    case WM_DESTROY: KillTimer(window, 1); PostQuitMessage(0); return 0;
    default: return DefWindowProcW(window, msg, wparam, lparam);
    }
}

int WINAPI wWinMain(HINSTANCE instance, HINSTANCE previous, PWSTR command, int show)
{
    (void)previous;
    (void)command;
    SetProcessDPIAware();
    WNDCLASSW cls = {0};
    cls.hInstance = instance;
    cls.lpszClassName = L"NewMoonDiary";
    cls.lpfnWndProc = window_proc;
    cls.hCursor = LoadCursorW(NULL, MAKEINTRESOURCEW(32512));
    if (!RegisterClassW(&cls)) return 1;

    app.tiny = CreateFontW(15, 0, 0, 0, FW_NORMAL, 0, 0, 0, DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, 0, L"Microsoft JhengHei");
    app.body = CreateFontW(19, 0, 0, 0, FW_SEMIBOLD, 0, 0, 0, DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, 0, L"Microsoft JhengHei");
    app.menu_title = CreateFontW(33, 0, 0, 0, FW_BOLD, 0, 0, 0, DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, 0, L"Microsoft JhengHei");
    app.title_font = CreateFontW(66, 0, 0, 0, FW_BOLD, 0, 0, 0, DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, 0, L"Microsoft JhengHei");

    GetModuleFileNameW(NULL, app.save, MAX_PATH);
    wchar_t *filename = wcsrchr(app.save, L'\\');
    if (filename) *++filename = 0;
    else app.save[0] = 0;
    if (wcslen(app.save) + 22 >= MAX_PATH) app.save[0] = 0;
    wcscat(app.save, L"new-moon.save");
    app.save_found = GetFileAttributesW(app.save) != INVALID_FILE_ATTRIBUTES;
    app.hwnd = CreateWindowExW(0, cls.lpszClassName, L"新月鎮日記", WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN,
                  CW_USEDEFAULT, CW_USEDEFAULT, 1180, 826, NULL, NULL, instance, NULL);
    if (!app.hwnd) return 1;
    app.name_field = CreateWindowExW(0, L"EDIT", L"小安", WS_CHILD | WS_VISIBLE | ES_AUTOHSCROLL,
                   0, 0, 0, 0, app.hwnd, NULL, instance, NULL);
    ImmAssociateContext(app.hwnd, NULL);
    ImmAssociateContextEx(app.name_field, NULL, IACE_DEFAULT);
    SendMessageW(app.name_field, EM_SETLIMITTEXT, NAME_CAP - 1, 0);
    SendMessageW(app.name_field, WM_SETFONT, (WPARAM)app.menu_title, TRUE);
    WNDPROC edit_proc = (WNDPROC)SetWindowLongPtrW(app.name_field, GWLP_WNDPROC, (LONG_PTR)edit_input);
    SetPropW(app.name_field, L"oldproc", (HANDLE)edit_proc);
    size_name_field();
    SetTimer(app.hwnd, 1, 120, NULL);
    ShowWindow(app.hwnd, show);
    UpdateWindow(app.hwnd);

    MSG msg;
    while (GetMessageW(&msg, NULL, 0, 0) > 0) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }
    DeleteObject(app.tiny);
    DeleteObject(app.body);
    DeleteObject(app.menu_title);
    DeleteObject(app.title_font);
    return 0;
}
