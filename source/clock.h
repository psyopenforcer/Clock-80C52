// clock.h
// Счёт времени и календарь.

#ifndef CLOCK_H
#define CLOCK_H

#include "compat.h"

// Биты событий, которые возвращает clock_second
#define EV_MIN  0x01   // началась новая минута
#define EV_HOUR 0x02   // начался новый час
#define EV_DAY  0x04   // начались новые сутки

extern u8 hh, mm, ss;
// Число, месяц и год без тысячелетия (26 значит 2026)
extern u8 day, mon, year;

u8   days_in_month(u8 m, u8 y); // сколько дней в месяце m года y
u8   clock_second(void);
void clock_clamp_day(void);     // не дать числу выйти за длину месяца

#endif
