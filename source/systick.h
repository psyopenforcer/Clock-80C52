// systick.h
// Системный таймер и общие с прерыванием переменные.

#ifndef SYSTICK_H
#define SYSTICK_H

#include "compat.h"

// volatile говорит компилятору, что переменную меняет прерывание,
// поэтому её нельзя держать в регистре и надо каждый раз читать из памяти
// Сколько секунд ещё не обработал главный цикл
extern volatile u8  sec_pending;
extern volatile u8  flag10ms;      // поднимается каждые 10 мс
// Сколько прерываний прошло в текущей секунде
extern volatile u16 tick_cnt;
// Готовые коды сегментов для каждого разряда
extern volatile u8  seg_buf[4];
extern volatile u8  bright_on;     // сколько тиков из 8 разряд светится
extern volatile u8  bz_tone;       // единица включает звук 2 кГц

// Настроить таймер 0 и разрешить прерывания
void systick_init(void);
// Единица в первой половине секунды, для мигания
u8   systick_phase(void);
void systick_reset_second(void);   // начать текущую секунду сначала
void systick_compensate(u16 elapsed_us, u8 tl0_start, u8 tf0_start);

// SDCC требует, чтобы прототип обработчика прерывания был виден
// в том файле, где находится функция main
void timer0_isr(void) INTERRUPT(1) USING(1);

#endif
