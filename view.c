#include "app.h"
#include "content/story.h"

#include <stdlib.h>

static const COLORREF ink = RGB(36, 49, 53);
static const COLORREF muted = RGB(79, 99, 97);
static const COLORREF paper = RGB(250, 240, 216);
static const COLORREF cream = RGB(255, 248, 230);
static const COLORREF border = RGB(218, 204, 170);
static const COLORREF teal = RGB(35, 96, 90);
static const COLORREF gold = RGB(251, 194, 107);

static COLORREF blend(COLORREF a, COLORREF b, int mix)
{
    return RGB((GetRValue(a) * (100 - mix) + GetRValue(b) * mix) / 100,
               (GetGValue(a) * (100 - mix) + GetGValue(b) * mix) / 100,
               (GetBValue(a) * (100 - mix) + GetBValue(b) * mix) / 100);
}

static void box(HDC dc, int x, int y, int w, int h, COLORREF color)
{
    SetDCBrushColor(dc, color);
    RECT r = {x, y, x + w, y + h};
    FillRect(dc, &r, (HBRUSH)GetStockObject(DC_BRUSH));
}

static void disc(HDC dc, int x, int y, int w, int h, COLORREF color)
{
    HGDIOBJ pen = SelectObject(dc, GetStockObject(NULL_PEN));
    HGDIOBJ brush = SelectObject(dc, GetStockObject(DC_BRUSH));
    SetDCBrushColor(dc, color);
    Ellipse(dc, x, y, x + w, y + h);
    SelectObject(dc, brush);
    SelectObject(dc, pen);
}

static void peak(HDC dc, Point a, Point b, Point c, COLORREF color)
{
    POINT points[] = {{a.x,a.y}, {b.x,b.y}, {c.x,c.y}};
    HGDIOBJ pen = SelectObject(dc, GetStockObject(NULL_PEN));
    HGDIOBJ brush = SelectObject(dc, GetStockObject(DC_BRUSH));
    SetDCBrushColor(dc, color);
    Polygon(dc, points, 3);
    SelectObject(dc, brush);
    SelectObject(dc, pen);
}

static void frame(HDC dc, int x, int y, int w, int h, COLORREF color)
{
    RECT r = {x, y, x + w, y + h};
    SetDCBrushColor(dc, color);
    FrameRect(dc, &r, (HBRUSH)GetStockObject(DC_BRUSH));
}

static void text(HDC dc, HFONT font, int x, int y, COLORREF color, const wchar_t *value)
{
    HGDIOBJ old = SelectObject(dc, font);
    SetBkMode(dc, TRANSPARENT);
    SetTextColor(dc, color);
    TextOutW(dc, x, y, value, (int)wcslen(value));
    SelectObject(dc, old);
}

static void paragraph(HDC dc, HFONT font, int x, int y, int w, int h, COLORREF color, const wchar_t *value)
{
    RECT r = {x, y, x + w, y + h};
    HGDIOBJ old = SelectObject(dc, font);
    SetBkMode(dc, TRANSPARENT);
    SetTextColor(dc, color);
    DrawTextW(dc, value, -1, &r, DT_WORDBREAK | DT_NOPREFIX);
    SelectObject(dc, old);
}

static void wash(HDC dc, int x, int y, int w, int h, COLORREF top, COLORREF bottom)
{
    for (int i = 0; i < h; i += 4) box(dc, x, y + i, w, h - i < 4 ? h - i : 4, blend(top, bottom, 100 * i / h));
}

static void meter(HDC dc, int x, int y, int width, int level, COLORREF color)
{
    box(dc, x, y, width, 7, RGB(225, 215, 189));
    if (level > 0) box(dc, x, y, width * (level > 100 ? 100 : level) / 100, 7, color);
}

static void button(HDC dc, HFONT font, int x, int y, int w, int h, bool active, const wchar_t *label)
{
    box(dc, x, y, w, h, active ? teal : cream);
    frame(dc, x, y, w, h, active ? teal : border);
    text(dc, font, x + 12, y + (h - (font ? 18 : 16)) / 2 - 1, active ? cream : ink, label);
}

static void landscape(HDC dc, int x, int y, int w, int h, int anim, bool moonlit)
{
    int horizon = y + 6 * h / 10;
    COLORREF top = moonlit ? RGB(24, 57, 73) : RGB(109, 163, 175);
    COLORREF light = moonlit ? RGB(124, 138, 132) : RGB(248, 213, 155);
    wash(dc, x, y, w, horizon - y, top, light);
    int mx = x + w * 68 / 100;
    int my = y + h / 8;
    int size = h / 8;
    disc(dc, mx, my, size, size, moonlit ? RGB(255, 231, 171) : RGB(255, 238, 185));
    if (moonlit) disc(dc, mx + size / 3, my - 2, size * 3 / 4, size * 3 / 4, blend(top, light, 22));
    for (int i = 0; i < 7; ++i) {
        int star_x = x + 24 + (i * 137 + 49) % (w - 50);
        int star_y = y + 24 + (i * 41) % (h / 4);
        if (moonlit) box(dc, star_x, star_y, 3, 3, i % 2 ? cream : RGB(149, 191, 182));
    }
    peak(dc, (Point){x,horizon}, (Point){x+w*25/100,y+h*28/100}, (Point){x+w*58/100,horizon}, RGB(63, 108, 105));
    peak(dc, (Point){x+w*27/100,horizon}, (Point){x+w*62/100,y+h*37/100}, (Point){x+w,horizon}, RGB(55, 98, 103));
    wash(dc, x, horizon, w, y + h - horizon, RGB(42, 107, 111), RGB(32, 65, 80));
    for (int i = 0; i < 23; ++i) {
        int wave_x = x + (i * 53 + anim / 3) % (w - 58);
        int wave_y = horizon + 8 + i * 17 % (h * 3 / 10);
        box(dc, wave_x, wave_y, 14 + i * 11 % 40, 2, blend(RGB(59, 132, 134), light, i % 4 * 12));
    }
    box(dc, x, y + h - 55, w, 55, RGB(32, 67, 59));
    for (int i = 0; i < 19; ++i) {
        int gx = x + (i * 53 + 8) % (w - 25);
        int gy = y + h - 45 - 3 * (i % 6);
        peak(dc, (Point){gx, y+h-12}, (Point){gx+6,gy}, (Point){gx+14,y+h-12}, i % 2 ? RGB(51,101,76) : RGB(41,83,72));
    }
}

static void house(HDC dc, int x, int y, int w, int h, COLORREF wall, COLORREF roof, bool lit)
{
    box(dc, x + w / 12, y + h / 3, w * 5 / 6, h * 2 / 3, wall);
    peak(dc, (Point){x,y+h*42/100}, (Point){x+w/2,y}, (Point){x+w,y+h*42/100}, roof);
    box(dc, x + w * 43 / 100, y + h * 62 / 100, w / 7, h * 38 / 100, RGB(86, 67, 56));
    box(dc, x + w * 21 / 100, y + h * 56 / 100, w / 7, h / 5, lit ? gold : RGB(130, 169, 156));
    box(dc, x + w * 68 / 100, y + h * 56 / 100, w / 7, h / 5, lit ? gold : RGB(130, 169, 156));
}

static void person(HDC dc, int x, int y, int scale, int style, COLORREF shirt)
{
    COLORREF hair = style == 2 ? RGB(217, 211, 193) : RGB(50, 40, 43);
    int s = scale;
    disc(dc, x + s, y + 8*s, 8*s, 3*s, RGB(60, 70, 55));
    box(dc, x + 3*s, y + 8*s, 2*s, 2*s, RGB(44, 56, 61));
    box(dc, x + 6*s, y + 8*s, 2*s, 2*s, RGB(44, 56, 61));
    box(dc, x + 2*s, y + 5*s, 7*s, 4*s, shirt);
    box(dc, x + 2*s, y + s, 7*s, 5*s, hair);
    box(dc, x + 3*s, y + 3*s, 5*s, 3*s, RGB(232, 173, 127));
    if (style == 1) box(dc, x + 2*s, y + 4*s, s, 3*s, hair);
    if (style == 2) disc(dc, x + 2*s, y, 7*s, 3*s, hair);
    box(dc, x + 4*s, y + 4*s, s, s, ink);
    box(dc, x + 7*s, y + 4*s, s, s, ink);
}

static void draw_title(HDC dc, const App *app)
{
    box(dc, 0, 0, CANVAS_W, CANVAS_H, paper);
    landscape(dc, 0, 0, 720, CANVAS_H, app->frames, true);
    text(dc, app->tiny, 48, 47, cream, L"新月鎮・沿海小鎮");
    text(dc, app->title_font, 43, 107, cream, L"新月鎮日記");
    text(dc, app->body, 48, 216, RGB(245, 216, 160), L"沿著溪往上走，就是阿嫲的農場。");
    house(dc, 104, 491, 214, 172, RGB(172, 153, 122), RGB(128, 71, 61), true);
    person(dc, 344, 612, 7, app->gender, RGB(199, 113, 77));
    text(dc, app->tiny, 48, 737, cream, L"春季・第一週");
    text(dc, app->menu_title, 775, 103, ink, L"回到新月鎮");
    text(dc, app->tiny, 777, 213, muted, L"主角名字");
    box(dc, 774, 240, 326, 52, cream);
    frame(dc, 774, 240, 326, 52, border);
    text(dc, app->tiny, 777, 306, muted, L"選擇角色");
    button(dc, app->body, 775, 333, 155, 45, app->gender == 0, L"1　男性");
    button(dc, app->body, 945, 333, 155, 45, app->gender == 1, L"2　女性");
    button(dc, app->body, 775, 403, 325, 46, app->gentle, app->gentle ? L"G　夜間怪物：較少" : L"G　夜間怪物：一般");
    button(dc, app->body, 775, 493, 325, 54, true, L"Enter　開始新遊戲");
    if (app->save_found) button(dc, app->body, 775, 565, 325, 47, false, L"L　繼續上次的日記");
    paragraph(dc, app->tiny, 777, 642, 326, 95, muted, app->status[0] ? app->status : L"新的一天會在睡覺後儲存。");
}

static void intro_art(HDC dc, const App *app)
{
    int dx = 54, dy = 65, w = 1072, h = 457;
    if (app->intro == 3 || app->intro == 4) {
        landscape(dc, dx, dy, w, h, app->frames * 8, false);
        if (app->intro == 3) {
            box(dc, dx, dy, w, 36, ink);
            box(dc, dx, dy + h - 29, w, 29, ink);
            box(dc, dx + 348, dy, 17, h, ink);
            box(dc, dx + 715, dy, 17, h, ink);
            box(dc, dx + 74, dy + h - 51, 127, 51, RGB(78, 101, 102));
            box(dc, dx + 850, dy + h - 51, 127, 51, RGB(78, 101, 102));
        } else {
            house(dc, dx + 96, dy + 194, 325, 191, RGB(223, 213, 178), RGB(146, 78, 65), false);
            box(dc, dx + 60, dy + 396, 952, 17, RGB(173, 158, 123));
            person(dc, dx + 617, dy + 268, 12, 0, RGB(58, 107, 94));
            person(dc, dx + 777, dy + 268, 12, app->gender, RGB(185, 94, 65));
        }
    } else if (app->intro == 1) {
        wash(dc, dx, dy, w, h, RGB(158, 108, 72), RGB(82, 78, 68));
        box(dc, dx + 255, dy + 57, 556, 344, RGB(203, 167, 119));
        box(dc, dx + 267, dy + 44, 531, 342, cream);
        frame(dc, dx + 281, dy + 59, 503, 312, border);
        text(dc, app->menu_title, dx + 315, dy + 91, teal, L"乖孫，回來看看。");
        for (int i = 0; i < 5; ++i) box(dc, dx + 315, dy + 160 + i * 28, 420 - i * 19, 2, border);
        text(dc, app->body, dx + 666, dy + 319, muted, L"阿嫲");
    } else {
        wash(dc, dx, dy, w, h, RGB(65, 96, 104), RGB(167, 158, 117));
        box(dc, dx + 81, dy + 65, 287, 200, ink);
        landscape(dc, dx + 92, dy + 77, 265, 176, 0, true);
        box(dc, dx + 185, dy + 77, 9, 176, ink);
        box(dc, dx + 91, dy + 161, 266, 9, ink);
        box(dc, dx + 70, dy + 350, 933, 22, RGB(108, 73, 57));
        person(dc, dx + 406, dy + 223, 13, app->gender, RGB(179, 108, 76));
        box(dc, dx + 539, dy + 332, 65, 12, cream);
        if (app->intro == 2) {
            box(dc, dx + 650, dy, 422, h, RGB(125, 108, 89));
            box(dc, dx + 703, dy + 252, 302, 95, RGB(108, 73, 57));
            box(dc, dx + 710, dy + 257, 210, 51, RGB(194, 204, 169));
            box(dc, dx + 912, dy + 254, 69, 45, cream);
            disc(dc, dx + 923, dy + 247, 50, 35, RGB(217, 211, 193));
            box(dc, dx + 930, dy + 265, 30, 20, RGB(226, 172, 137));
        } else {
            box(dc, dx + 656, dy + 210, 209, 108, ink);
            box(dc, dx + 665, dy + 219, 191, 90, RGB(125, 172, 163));
            box(dc, dx + 748, dy + 317, 20, 30, ink);
        }
    }
    frame(dc, dx, dy, w, h, border);
}

static void draw_intro(HDC dc, const App *app)
{
    box(dc, 0, 0, CANVAS_W, CANVAS_H, paper);
    const IntroScene *scene = &intro_scene[app->intro];
    intro_art(dc, app);
    text(dc, app->tiny, 56, 542, teal, scene->location);
    text(dc, app->menu_title, 55, 575, ink, scene->heading);
    paragraph(dc, app->body, 55, 631, 920, 68, ink, scene->text);
    text(dc, app->tiny, 55, 730, muted, L"空白鍵／點擊　下一幕　　Esc　跳過開場");
    for (int i = 0; i < (int)_countof(intro_scene); ++i) box(dc, 1008 + i * 23, 732, 15, 4, i == app->intro ? teal : border);
}

static void draw_tile(HDC dc, const App *app, int x, int y, int shade)
{
    const Game *game = &app->game;
    Tile tile = game->land[y][x];
    int left = MAP_X + x * TILE_SIZE, top = MAP_Y + y * TILE_SIZE;
    int fleck = (x * 31 + y * 17) % 7;
    COLORREF night = RGB(37, 57, 89);
    COLORREF grass = blend(RGB(138, 173, 104), RGB(114, 153, 96), fleck * 9);
    if (x > 11 && y < 8) grass = blend(grass, RGB(59, 110, 88), 29);
    COLORREF color = grass;
    if (tile == BORDER) color = RGB(89, 117, 87);
    if (tile == FIELD) color = RGB(176, 139, 92);
    if (tile == TILLED) color = (game->plots[y][x].watered || game_raining(game)) ? RGB(124, 88, 63) : RGB(159, 115, 75);
    if (tile == PATH) color = RGB(199, 178, 126);
    if (tile == CREEK || tile == RIVER || tile == SEA || tile == BROKEN || tile == BRIDGE)
        color = tile == SEA ? RGB(64, 135, 160) : RGB(66, 147, 152);
    box(dc, left, top, TILE_SIZE, TILE_SIZE, blend(color, night, shade));

    switch (tile) {
    case CREEK: case RIVER: case SEA: {
        int offset = (x * 4 + y * 3 + app->frames / 2) % 15;
        box(dc, left + 2 + offset, top + 8, 12, 2, blend(RGB(128, 194, 184), night, shade));
        box(dc, left + 2 + (offset + 8) % 15, top + 23, 10, 2, blend(RGB(99, 177, 180), night, shade));
        break;
    }
    case BRIDGE: case BROKEN:
        for (int i = 0; i < 6; ++i) if (tile == BRIDGE || i < 2 || i == 5)
            box(dc, left + i * 5, top + 6, 4, 21, blend(RGB(198, 143, 88), night, shade / 2));
        break;
    case TREE:
        box(dc, left+14, top+17, 6, 13, blend(RGB(103, 71, 55), night, shade));
        disc(dc, left+2, top+7, 29, 18, blend(RGB(54, 112, 79), night, shade));
        disc(dc, left+8, top+1, 21, 23, blend(RGB(80, 131, 83), night, shade));
        disc(dc, left+9, top+3, 10, 8, blend(RGB(125, 162, 91), night, shade));
        break;
    case ROCK:
        disc(dc, left+4, top+14, 25, 15, blend(RGB(104, 111, 104), night, shade));
        disc(dc, left+6, top+10, 20, 14, blend(RGB(152, 157, 133), night, shade));
        break;
    case TILLED: {
        const Plot *plot = &game->plots[y][x];
        frame(dc, left+1, top+1, 30, 30, blend(RGB(114, 82, 62), night, shade));
        for (int i = 0; i < 3; ++i) box(dc, left+6, top+7+i*8, 20, 2, blend(RGB(195, 148, 97), night, shade));
        if (plot->crop) {
            int size = plot->growth >= 2 ? 12 : 8;
            box(dc, left+15, top+10, 3, 14, blend(RGB(76, 134, 66), night, shade));
            disc(dc, left+9, top+13, size, 9, blend(RGB(110, 158, 66), night, shade));
            disc(dc, left+16, top+8, size-2, 9, blend(RGB(155, 188, 82), night, shade));
            if (plot->growth >= crop_info[plot->crop - 1].nights) {
                static const COLORREF fruit[CROP_COUNT] = {RGB(246, 199, 100), RGB(180, 209, 122), RGB(240, 141, 72), RGB(224, 77, 73)};
                disc(dc, left+12, top+5, 11, 10, fruit[plot->crop - 1]);
            }
        }
        break;
    }
    case HOUSE: box(dc, left, top, 32, 32, blend(RGB(180, 116, 76), night, shade)); break;
    case DOOR: box(dc, left+7, top+4, 18, 23, RGB(172, 113, 63)); box(dc, left+20, top+14, 3, 4, gold); break;
    case BOX: box(dc, left+4, top+10, 24, 19, RGB(134, 87, 52)); box(dc, left+2, top+10, 28, 5, RGB(212, 161, 93)); break;
    case NOTICE: box(dc, left+7, top+8, 19, 19, RGB(125, 84, 59)); box(dc, left+9, top+9, 15, 12, cream); break;
    case SEED_STALL: case ANIMAL_STALL: case FURNITURE_STALL: {
        COLORREF awning = tile == SEED_STALL ? RGB(221, 153, 71) : tile == ANIMAL_STALL ? RGB(123, 146, 109) : RGB(181, 115, 100);
        box(dc, left+4, top+8, 24, 22, blend(RGB(131, 91, 57), night, shade));
        box(dc, left+2, top+4, 28, 9, blend(awning, night, shade));
        for (int i = 0; i < 3; ++i) box(dc, left+5+i*8, top+4, 4, 9, blend(cream, night, shade));
        break;
    }
    case CLINIC: case REST_HOUSE: case STORE:
        house(dc, left+1, top+1, 30, 30, blend(cream, night, shade / 2),
              tile == CLINIC ? RGB(151, 82, 81) : tile == STORE ? teal : RGB(107, 95, 123), true);
        if (tile == CLINIC) box(dc, left+14, top+14, 5, 5, RGB(172, 67, 59));
        break;
    case FISHER: case CARPENTER:
        person(dc, left+4, top+1, 2, tile == FISHER ? 2 : 1, tile == FISHER ? RGB(80, 139, 154) : RGB(184, 127, 81));
        break;
    case GRASS: case FIELD: case WEEDS:
        box(dc, left + 4 + fleck, top + 21, 7, 2, blend(RGB(112, 151, 91), night, shade));
        if (tile == WEEDS || fleck == 2) {
            box(dc, left+14, top+10, 2, 12, blend(RGB(69, 124, 73), night, shade));
            box(dc, left+11, top+13, 9, 2, blend(RGB(69, 124, 73), night, shade));
            if (tile == WEEDS) box(dc, left+13, top+8, 4, 5, blend(RGB(242, 226, 153), night, shade));
        }
        break;
    default: break;
    }
}

static void map_label(HDC dc, const App *app, int x, int y, int width, const wchar_t *label)
{
    int left = MAP_X + x * TILE_SIZE;
    int top = MAP_Y + y * TILE_SIZE;
    box(dc, left, top+4, width, 22, RGB(48, 76, 67));
    text(dc, app->tiny, left+5, top+5, cream, label);
}

static void town_map(HDC dc, const App *app)
{
    const Game *game = &app->game;
    int shade = game->minute >= NIGHT ? 54 : game->minute >= 1080 ? 22 : game_raining(game) ? 18 : 0;
    for (int y = 0; y < MAP_H; ++y) for (int x = 0; x < MAP_W; ++x) draw_tile(dc, app, x, y, shade);
    house(dc, MAP_X + 63, MAP_Y + 23, 132, 69, blend(RGB(232, 209, 158), ink, shade/2), RGB(153, 79, 66), true);
    map_label(dc, app, 12, 1, 133, L"溪對岸・林地");
    map_label(dc, app, 2, 13, 178, L"中央廣場・市集");
    map_label(dc, app, 12, 13, 173, L"診所・阿嫲・67");
    map_label(dc, app, 21, 14, 125, L"港邊・海釣");
    if (shade >= 54) {
        disc(dc, MAP_X+99, MAP_Y+92, 9, 10, gold);
        for (int i = 0; i < MAX_MONSTERS; ++i) {
            const Monster *monster = &game->monsters[i];
            if (!monster->hp) continue;
            int x = MAP_X + monster->at.x * TILE_SIZE;
            int y = MAP_Y + monster->at.y * TILE_SIZE;
            int bump = monster->warning ? app->frames % 2 * 3 : app->frames % 3;
            disc(dc, x+2, y+13-bump, 27, 16+bump, monster->warning ? RGB(216, 124, 104) : RGB(155, 121, 178));
            box(dc, x+10, y+18-bump, 3, 4, ink);
            box(dc, x+21, y+18-bump, 3, 4, ink);
            if (monster->warning) text(dc, app->body, x+13, y-6, gold, L"!");
        }
    }
    if (game_raining(game)) for (int i = 0; i < 77; ++i) {
        int px = MAP_X + 2 + (i * 67 + app->frames * 5) % (MAP_W * TILE_SIZE - 6);
        int py = MAP_Y + 1 + (i * 31 + app->frames * 9) % (MAP_H * TILE_SIZE - 8);
        box(dc, px, py, 1, 5, RGB(183, 207, 203));
    }
    Point front = game_front(game);
    if (front.x > 0 && front.y > 0 && front.x < MAP_W - 1 && front.y < MAP_H - 1) {
        int x = MAP_X + front.x * TILE_SIZE;
        int y = MAP_Y + front.y * TILE_SIZE;
        frame(dc, x+1, y+1, 30, 30, gold);
        frame(dc, x+2, y+2, 28, 28, gold);
    }
    person(dc, MAP_X + game->player.x*TILE_SIZE + 2, MAP_Y + game->player.y*TILE_SIZE - 7,
           3, game->gender, RGB(209, 111, 73));
    frame(dc, MAP_X, MAP_Y, MAP_W*TILE_SIZE, MAP_H*TILE_SIZE, RGB(92, 117, 87));
}

static const wchar_t *target_name(Tile tile)
{
    switch (tile) {
    case DOOR: return L"E　回農舍";
    case BOX: return L"E　出貨箱";
    case NOTICE: return L"E　市場公告欄";
    case SEED_STALL: return L"E　種子攤・許春枝";
    case ANIMAL_STALL: return L"E　動物攤";
    case FURNITURE_STALL: return L"E　家具攤";
    case CLINIC: return L"E　慧真診所";
    case REST_HOUSE: return L"E　探望阿嫲";
    case STORE: return L"E　67 便利店・小滿";
    case FISHER: return L"E　蔡海生";
    case CARPENTER: case BROKEN: return L"E　找明珠修橋";
    case CREEK: case RIVER: case SEA: return L"7＋空白鍵　釣魚";
    case TILLED: return L"空白鍵　種植、澆水或收成";
    default: return L"方向鍵／WASD　移動";
    }
}

static void draw_world(HDC dc, const App *app)
{
    const Game *game = &app->game;
    box(dc, 0, 0, CANVAS_W, CANVAS_H, paper);
    text(dc, app->menu_title, 31, 20, ink, L"新月鎮日記");
    wchar_t line[130];
    swprintf(line, _countof(line), L"春季第 %d 天　%ls　%02d:%02d　%ls", game->day,
             weekday[(game->day - 1) % 7], game->minute / 60 % 24, game->minute % 60,
             game_raining(game) ? L"下雨" : game->minute >= NIGHT ? L"入夜" : L"晴天");
    text(dc, app->body, 33, 78, teal, line);
    swprintf(line, _countof(line), L"%ls　%ls", game->name, app->status);
    box(dc, 32, 113, 832, 44, cream);
    frame(dc, 32, 113, 832, 44, border);
    paragraph(dc, app->tiny, 43, 124, 809, 32, ink, line);
    town_map(dc, app);

    box(dc, 883, 24, 265, 658, cream);
    frame(dc, 883, 24, 265, 658, border);
    swprintf(line, _countof(line), L"%d 元", game->cash);
    text(dc, app->menu_title, 900, 38, ink, line);
    swprintf(line, _countof(line), L"體力　%d／100", game->stamina);
    text(dc, app->tiny, 901, 91, ink, line);
    meter(dc, 901, 114, 224, game->stamina, RGB(86, 139, 102));
    swprintf(line, _countof(line), L"生命　%d／100", game->health);
    text(dc, app->tiny, 901, 134, ink, line);
    meter(dc, 901, 157, 224, game->health, RGB(196, 112, 103));
    box(dc, 900, 185, 226, 1, border);
    text(dc, app->body, 900, 199, teal, L"第一週的日記");
    static const Milestone tasks[] = {VISIT, PLANTED, MARKET, REPAIRED, DELIVERED, CAUGHT, HARVESTED, MEMORY, FOUGHT};
    static const wchar_t *const names[] = {L"探望阿嫲", L"種下第一批種子", L"逛春枝的種子攤", L"修好溪上的小橋", L"幫春枝跑一趟 67", L"釣到第一尾魚", L"收成第一批作物", L"留下一頁阿嫲的回憶", L"探索夜晚的溪對岸"};
    for (int i = 0; i < (int)_countof(tasks); ++i) {
        int y = 237 + i*27;
        bool done = game_has(game, tasks[i]);
        box(dc, 901, y+3, 12, 12, done ? teal : paper);
        if (!done) frame(dc, 901, y+3, 12, 12, border);
        text(dc, app->tiny, 923, y, done ? teal : ink, names[i]);
    }
    box(dc, 900, 495, 226, 1, border);
    paragraph(dc, app->body, 900, 507, 225, 33, teal, target_name(game_tile(game, game_front(game))));
    paragraph(dc, app->tiny, 900, 547, 224, 64, muted, L"T 等到整點　Shift 後退閃避\nQ 換種子　空白鍵用工具\n門口按 E 可回家睡覺");
    button(dc, app->tiny, 898, 625, 114, 43, false, L"Tab　日記");
    button(dc, app->tiny, 1023, 625, 124, 43, false, L"B　背包");

    for (int i = 0; i < TOOL_COUNT; ++i) {
        int x = 32 + 104*i;
        bool active = game->tool == i;
        box(dc, x, 711, 101, 48, active ? teal : cream);
        frame(dc, x, 711, 101, 48, active ? teal : border);
        swprintf(line, _countof(line), L"%d　%ls", i+1, tool_name[i]);
        text(dc, app->tiny, x+7, 722, active ? cream : ink, line);
        if (i == PLANT) text(dc, app->tiny, x+7, 741, active ? gold : muted, crop_info[game->selected_seed].name);
    }
    swprintf(line, _countof(line), L"水壺 %d／12　月露 %d", game->can_water, game->dew);
    text(dc, app->tiny, 899, 717, muted, line);
    if (game->pending) {
        swprintf(line, _countof(line), L"明日出貨收入 %d 元", game->pending);
        text(dc, app->tiny, 899, 741, teal, line);
    }
}

static void draw_room(HDC dc, const App *app)
{
    int x = 737, y = 210;
    box(dc, x, y, 132, 90, RGB(209, 174, 121));
    box(dc, x, y, 132, 18, RGB(172, 138, 105));
    box(dc, x+12, y+30, 28, 47, RGB(116, 81, 59));
    box(dc, x+15, y+33, 22, 15, cream);
    box(dc, x+15, y+49, 22, 24, RGB(92, 141, 126));
    box(dc, x+52, y+21, 26, 42, RGB(129, 87, 61));
    box(dc, x+64, y+23, 2, 30, border);
    box(dc, x+87, y+49, 34, 24, RGB(107, 79, 60));
    box(dc, x+95, y+75, 16, 10, app->game.furniture & 1 ? RGB(228, 184, 113) : RGB(131, 96, 68));
    if (app->game.furniture & 2) box(dc, x+93, y+53, 19, 17, RGB(190, 105, 92));
    if (app->game.furniture & 4) disc(dc, x+107, y+37, 13, 16, gold);
}

static void draw_menu(HDC dc, const App *app)
{
    Menu menu;
    app_menu(app, &menu);
    box(dc, 269, 149, 638, 515, RGB(107, 110, 88));
    box(dc, 278, 155, 620, 496, cream);
    frame(dc, 278, 155, 620, 496, border);
    box(dc, 278, 155, 620, 6, teal);
    text(dc, app->tiny, 302, 183, teal, menu.label);
    text(dc, app->menu_title, 300, 211, ink, menu.heading);
    int width = app->panel == HOME_PANEL || app->panel == GRANDMA ? 420 : 555;
    paragraph(dc, app->body, 301, 271, width, 113, ink, menu.story);
    if (app->panel == HOME_PANEL) draw_room(dc, app);
    if (app->panel == GRANDMA) person(dc, 745, 217, 10, 2, RGB(130, 138, 152));
    button(dc, app->tiny, 827, 169, 54, 32, false, L"關閉");
    for (int i = 0; i < menu.count; ++i) {
        RECT r = app_option_rect(i, menu.count);
        wchar_t label[128];
        swprintf(label, _countof(label), L"%d　%ls", i+1, menu.options[i]);
        button(dc, app->tiny, r.left, r.top, r.right - r.left, r.bottom - r.top, app->focus == i, label);
    }
    text(dc, app->tiny, 301, 628, muted, L"方向鍵＋Enter 選擇　Esc 返回");
}

static void draw_fishing(HDC dc, const App *app)
{
    const Fishing *fish = &app->fishing;
    static const wchar_t *const phase_hint[] = {
        L"等一等，浮標還在水面。", L"魚在試探。等浮標真的沉下去。", L"浮標沉了！按一下空白鍵提竿。",
        L"魚往外衝。放開空白鍵，讓線鬆一些。", L"魚回頭了。按住空白鍵收線。",
        L"釣到了！按空白鍵把漁獲收進背包。", L"魚游走了。按空白鍵收好釣竿。"
    };
    box(dc, 309, 237, 560, 331, cream);
    frame(dc, 309, 237, 560, 331, teal);
    text(dc, app->menu_title, 332, 251, ink, fish->water == AT_CREEK ? L"溪邊拋竿" : fish->water == AT_RIVER ? L"鎮河拋竿" : L"海邊拋竿");
    wash(dc, 332, 310, 511, 77, RGB(102, 164, 164), RGB(58, 119, 134));
    for (int i = 0; i < 10; ++i) box(dc, 336 + (i*53 + app->frames*2)%475, 319 + i*9%56, 24, 2, RGB(149, 198, 184));
    if (fish->phase != BITE) {
        int bob = fish->phase == NIBBLE ? app->frames % 4 * 2 : app->frames % 2 * 2;
        disc(dc, 581, 344+bob, 18, 14, cream);
        box(dc, 584, 345+bob, 12, 5, RGB(204, 94, 77));
    }
    text(dc, app->body, 333, 400, teal, phase_hint[fish->phase]);
    text(dc, app->tiny, 333, 450, muted, L"線的張力");
    meter(dc, 333, 475, 234, fish->tension, RGB(202, 129, 82));
    text(dc, app->tiny, 596, 450, muted, L"收線進度");
    meter(dc, 596, 475, 247, fish->progress, teal);
    text(dc, app->tiny, 333, 526, muted, L"Esc　收竿　　滑鼠可按住收線");
}

static void draw_recap(HDC dc, const App *app)
{
    box(dc, 0, 0, CANVAS_W, CANVAS_H, paper);
    landscape(dc, 0, 0, 545, CANVAS_H, app->frames, true);
    house(dc, 130, 495, 180, 136, RGB(204, 176, 128), RGB(156, 91, 75), true);
    text(dc, app->tiny, 600, 89, teal, L"春季・第一週結束");
    text(dc, app->menu_title, 598, 126, ink, L"從今天起，這裡也是家。");
    wchar_t line[320];
    swprintf(line, _countof(line), L"%ls的第一週\n探望阿嫲 %d 天　%ls　%ls\n%ls\n\n%ls", app->game.name,
             app->game.visits, game_has(&app->game, CAUGHT) ? L"釣到第一尾魚" : L"記住了河邊的路",
             game_has(&app->game, HARVESTED) ? L"有了第一批收成" : L"熟悉了農舍的早晨",
             app->game.memory ? memory_text[app->game.memory] : L"新月鎮的天很快就黑了，溪水還是一直流。",
             app->game.goal ? goal_text[app->game.goal] : L"下次回來，再挑一件自己想做的事。");
    paragraph(dc, app->body, 600, 206, 506, 275, ink, line);
    button(dc, app->body, 600, 500, 279, 48, true, L"Enter　回到標題");
    paragraph(dc, app->tiny, 600, 568, 500, 65, muted, app->status);
}

void draw_game(HDC dc, const App *app)
{
    switch (app->stage) {
    case TITLE: draw_title(dc, app); break;
    case INTRO: draw_intro(dc, app); break;
    case WORLD:
        draw_world(dc, app);
        if (app->panel != CLOSED) draw_menu(dc, app);
        if (app->fishing_open) draw_fishing(dc, app);
        break;
    case RECAP: draw_recap(dc, app); break;
    }
}
