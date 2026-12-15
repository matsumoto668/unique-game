#ifndef NEW_MOON_STORY_H
#define NEW_MOON_STORY_H

#include <wchar.h>

typedef struct { const wchar_t *location, *heading, *text; } IntroScene;

static const IntroScene intro_scene[] = {
    {L"01  城裡・傍晚", L"辦公室的最後一盞燈", L"大學畢業才半年。你收好桌上的報表，才發現同事留下了一封從新月鎮寄來的信。"},
    {L"02  阿嫲的信", L"這塊地就交給你", L"乖孫，阿嫲這陣子走不遠了。你要是願意回來，農場就交給你。鑰匙在鎮長那裡，桌上有一包小麥。到的時候先吃飯，田放一晚也沒關係。"},
    {L"03  兩地・同一封信", L"一邊讀信，一邊等人", L"你靠著窗把信又讀一遍。新月鎮的休養小屋裡，阿嫲把桌邊的茶杯往旁邊挪，空出一個位置。"},
    {L"04  高鐵・向南", L"車窗外開始有田", L"手機剩下一格電。窗外的屋子越來越矮，田埂一條接著一條，遠處已看得見海。"},
    {L"05  田間車站", L"鎮長在出口等你", L"方清遠把鑰匙放進你手裡。「診所旁的小屋，阿嫲在那兒休息。農舍在溪這一側，順著路往上就到了。」"}
};

static const wchar_t *const memory_text[] = {
    L"", L"阿嫲問，我在城裡那半年，晚餐都跟誰吃。", L"阿嫲聽完我講開墾的事，叫我把手伸出來給她看看。",
    L"今天在阿嫲旁邊坐了一會。窗戶外的水聲一直都在。"
};

static const wchar_t *const goal_text[] = {
    L"", L"先存錢，讓農場有一間雞舍。", L"沿著港邊走，去釣一尾海魚。", L"把溪對岸的小路照亮。"
};

#endif
