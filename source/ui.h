// ui.h
// Пользовательский интерфейс.

#ifndef UI_H
#define UI_H

#include "compat.h"

// Состояния автомата
// Обычная работа, показ времени, даты, температуры, влажности
#define ST_SHOW  0
#define ST_MENU  1
#define ST_RING  2

// Экраны, которые сменяют друг друга в обычной работе
#define V_TIME 0
#define V_DATE 1
#define V_TEMP 2
#define V_HUM  3

// Состояние, текущий экран, пункт меню
extern u8 ui_state, ui_view, ui_item;
// Ступень яркости от 0 до 3 и формат 12 часов
extern u8 bright_lvl, fmt12;
// Картинка на индикаторе, единица в бите значит сегмент горит
extern u8 disp[4];

void ui_keys(u8 ev);
void ui_second(void);
void ui_render(void);

#endif
