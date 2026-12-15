#ifndef NEW_MOON_APP_H
#define NEW_MOON_APP_H

#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include "game.h"

enum { CANVAS_W = 1180, CANVAS_H = 784, MAP_X = 32, MAP_Y = 170, TILE_SIZE = 32 };

typedef enum { TITLE, INTRO, WORLD, RECAP } Stage;
typedef enum {
    CLOSED, HOME_PANEL, GRANDMA, SEEDS_PANEL, ANIMALS_PANEL, FURNITURE_PANEL,
    SHOP, CLINIC_PANEL, NOTICE_PANEL, BRIDGE_PANEL, DIARY, BAG, SHIPPING, FISHER_PANEL
} Panel;

typedef struct {
    const wchar_t *label;
    wchar_t heading[80], story[960], options[12][100];
    int count;
} Menu;

typedef struct {
    Game game;
    Fishing fishing;
    Stage stage;
    Panel panel;
    bool fishing_open, reel, save_found, gentle;
    int intro, gender, frames, focus;
    wchar_t status[168], player_name[NAME_CAP];
    HWND hwnd, name_field;
    HFONT tiny, body, menu_title, title_font;
    wchar_t save[MAX_PATH];
} App;

void app_menu(const App *app, Menu *menu);
RECT app_option_rect(int index, int count);
void draw_game(HDC dc, const App *app);

#endif
