// alarm.h
// Будильники и таймер обратного отсчёта.

#ifndef ALARM_H
#define ALARM_H

#include "compat.h"

// Кто сейчас подаёт сигнал
#define RING_NONE  0
#define RING_ALARM 1
#define RING_TIMER 2

#define SNOOZE_S   300u   // повтор будильника через 300 с, это 5 минут
#define RING_S     60u    // без нажатия кнопок сигнал смолкнет через 60 с
#define TMR_STEP_S 900u   // таймер ставится шагами по 900 с, это 15 минут

// Будильник 1, его часы, минуты и признак включения
extern u8  a1h, a1m, a1en;
extern u8  a2h, a2m, a2en;   // то же для будильника 2
// Таймер в шагах по 15 мин, ноль значит выключен
extern u8  tmr_idx;
extern u16 tmr_left;         // сколько секунд осталось до конца таймера
extern u16 snooze_left;      // сколько секунд осталось до повтора будильника
extern u8  ring_src;         // кто сейчас звонит

void alarm_second(u8 ev);
void alarm_stop(void);
void alarm_snooze(void);
void timer_start(void);

#endif
